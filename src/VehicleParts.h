#pragma once

// The parts (components) the game keeps for a vehicle, found from its own
// tables: one row of slot numbers per vehicle, one pool per kind of part. Only
// reads, through the memory reader of WheelLink.h, so it is tested on a made-up
// memory (tests/test_vehicle_parts.cpp). Research builds only: used to look for
// the nitro amount, the tyres' temperature and the driver's inputs.
//
// How the tables are found comes from ViceHook (MIT, NOTICE.md): the game has a
// small getter per kind of part, all of one shape,
//   row = id & 0x1FFFF; slot = u16 index[row * kinds + kind]; 0xFFFF = none
//   part = pool[kind].base + slot * pool[kind].stride
// and ViceHook's byte pattern finds the transmission's. The kinds known: 0x0C
// the driver's inputs, 0x10 the transmission (our gearbox is at +0x10 of it),
// 0x12 the drive (the engine object's address is at +0xF0), 0x17 the handling.

#include <cstdint>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include "WheelLink.h"

namespace wb {
namespace parts {

constexpr char kGetterPattern[] =
    "89 C8 25 00 00 3E 00 3D 00 00 04 00 75 3A 81 E1 FF FF 01 00 0F AF 0D ? ? ? ? 48 8B 05 ? ? ? ? 83 C1 10 "
    "0F B7 04 48 48 3D FF FF 00 00 74 17 48 8B 0D ? ? ? ? 48 0F AF 81 08 01 00 00 48 03 81 00 01 00 00 C3 31 C0 C3";
constexpr int kControl = 0x0C, kTransmission = 0x10, kDrive = 0x12, kHandling = 0x17;
constexpr int kGearboxAt = 0x10, kEngineAt = 0xF0;

struct Tables {
    uint32_t kinds = 0;      // how many kinds of part (the row length)
    uint64_t index = 0;      // u16[rows][kinds]
    uint64_t pools = 0;      // {u64 base, u64 stride}[kinds]
    bool ok() const { return kinds >= 0x18 && kinds <= 0x400 && link::plausiblePtr(index & ~3ull) && link::plausiblePtr(pools); }
};
struct Part { uint64_t at = 0, size = 0; bool ok() const { return at != 0; } };

// The tables from the getter's code at `getter`.
inline bool readTables(const link::Mem& m, uint64_t getter, Tables& out) {
    uint8_t code[71];
    if (!getter || !m.get(getter, code, sizeof code)) return false;
    auto global = [&](int disp, int next) {
        int32_t rel; std::memcpy(&rel, code + disp, 4);
        return getter + static_cast<uint64_t>(next) + static_cast<int64_t>(rel);
    };
    Tables t;
    if (!m.get(global(23, 27), &t.kinds, 4) || !m.get(global(30, 34), &t.index, 8) || !m.get(global(52, 56), &t.pools, 8) || !t.ok()) return false;
    out = t;
    return true;
}

inline bool pool(const link::Mem& m, const Tables& t, int kind, uint64_t& base, uint64_t& stride) {
    uint64_t p[2];
    if (kind < 0 || static_cast<uint32_t>(kind) >= t.kinds || !m.get(t.pools + 16ull * static_cast<uint64_t>(kind), p, sizeof p)) return false;
    base = p[0]; stride = p[1];
    return link::plausiblePtr(base) && stride >= 8 && stride <= 0x100000;
}

// The input test's verdict on one name: did the car do what that name is for,
// and stop when it was let go? 1 works, 0 nothing, -1 can't say (something else
// moved, or the driver did it). `want`: which reading should change.
enum class Input { None, Steer, Brake, Handbrake, Nitro };
struct Response { double steer = 0, brake = 0, hand = 0, nitro = 0, gas = 0; };
inline Input inputFor(const char* name) {
    const std::string n = name;
    auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
    if (has("HANDBRAKE") || has("handbrake") || has("hand_brake") || has("parking_brake") || has("e_brake")) return Input::Handbrake;
    if (has("BRAKE") || n == "brake") return Input::Brake;
    if (has("nitro")) return Input::Nitro;
    if (has("MOVE_LR") || has("STEER") || has("steer") || has("DRIVE_LR") || has("AXIS_X") || n == "turn" || n == "wheel" || n == "yaw") return Input::Steer;
    return Input::None;
}
inline int judgeInput(Input want, const Response& most, const Response& after) {   // both against the idle moment before
    const bool steer = std::fabs(most.steer) > 0.05, brake = most.brake > 0.05, hand = most.hand > 0.5, nitro = most.nitro > 0.01;
    const bool other = (want != Input::Steer && steer) || (want != Input::Brake && brake) || (want != Input::Handbrake && hand) ||
                       (want != Input::Nitro && nitro) || std::fabs(most.gas) > 0.05;
    const bool did = want == Input::Steer ? most.steer > 0.3 : want == Input::Brake ? most.brake > 0.3 : want == Input::Handbrake ? hand : want == Input::Nitro && nitro;
    const bool back = want == Input::Steer ? std::fabs(after.steer) < 0.1 : want == Input::Brake ? after.brake < 0.1 : want == Input::Handbrake ? after.hand < 0.5 : after.nitro < 0.01;
    if (did) return back && !(want != Input::Handbrake && other) ? 1 : -1;
    return other ? -1 : 0;
}

// Every row that says it has this part. The rows of vehicles that are gone keep
// their old numbers, so there can be more than one.
inline std::vector<int> rowsOf(const link::Mem& m, const Tables& t, int kind, uint64_t part, int maxRows = 8192) {
    std::vector<int> found;
    uint64_t base, stride;
    if (!pool(m, t, kind, base, stride) || part < base || (part - base) % stride) return found;
    const uint64_t slot = (part - base) / stride;
    if (slot >= 0xFFFF) return found;
    std::vector<uint16_t> row(t.kinds);
    for (int r = 0; r < maxRows; ++r) {
        if (!m.get(t.index + 2ull * t.kinds * static_cast<uint64_t>(r), row.data(), 2ull * t.kinds)) break;
        if (row[static_cast<size_t>(kind)] == slot) found.push_back(r);
    }
    return found;
}
// The one row that has it: -1 for none, -2 when more than one says so.
inline int rowOf(const link::Mem& m, const Tables& t, int kind, uint64_t part, int maxRows = 8192) {
    const auto v = rowsOf(m, t, kind, part, maxRows);
    return v.empty() ? -1 : v.size() > 1 ? -2 : v[0];
}

// Every part of the vehicle in this row (ok() false where it has none).
inline std::vector<Part> all(const link::Mem& m, const Tables& t, int row) {
    std::vector<Part> v(t.kinds);
    std::vector<uint16_t> slots(t.kinds);
    if (row < 0 || !m.get(t.index + 2ull * t.kinds * static_cast<uint64_t>(row), slots.data(), 2ull * t.kinds)) return v;
    for (uint32_t k = 0; k < t.kinds; ++k) {
        uint64_t base, stride;
        if (slots[k] == 0xFFFF || !pool(m, t, static_cast<int>(k), base, stride)) continue;
        v[k] = {base + slots[k] * stride, stride};
    }
    return v;
}

// joaat, the game's name hash (lower case).
inline uint32_t joaat(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) {
        h += static_cast<uint8_t>(*s >= 'A' && *s <= 'Z' ? *s + 32 : *s);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

// A recording of blocks of memory, each sample only what changed since the
// last (32-bit words), so minutes of a whole car fit in a few MB.
//   file   : "WBPR", u32 version 1
//   blocks : "BLKS", u32 n, n x {u32 what, i32 id, u64 address, u32 bytes}
//            (words are numbered across the blocks in this order; all start at 0)
//   sample : "SMPL", u32 ms, u32 signals, signals x f32, u32 n, n x {u32 word, u32 value}
//   note   : "NOTE", u32 ms, u32 bytes, text (UTF-8)
class Recorder {
public:
    struct Block { uint32_t what; int32_t id; uint64_t at; uint32_t bytes; };
    std::vector<uint8_t> out;                 // what is to be written; the owner empties it
    void start() { out.clear(); tag("WBPR"); u32(1); blocks_.clear(); last_.clear(); }
    void setBlocks(const std::vector<Block>& b) {
        blocks_ = b;
        size_t words = 0;
        tag("BLKS"); u32(static_cast<uint32_t>(b.size()));
        for (const Block& x : b) { u32(x.what); u32(static_cast<uint32_t>(x.id)); raw(&x.at, 8); u32(x.bytes); words += x.bytes / 4; }
        last_.assign(words, 0);
    }
    const std::vector<Block>& blocks() const { return blocks_; }
    // Reads every block and appends one sample. Unreadable pages keep their last words.
    void sample(const link::Mem& m, uint32_t ms, const std::vector<float>& signals) {
        tag("SMPL"); u32(ms); u32(static_cast<uint32_t>(signals.size()));
        raw(signals.data(), signals.size() * 4);
        const size_t countAt = out.size();
        u32(0);
        uint32_t n = 0;
        size_t word = 0;
        for (const Block& b : blocks_) {
            link::forEachRun(m, b.at, 0, static_cast<int>(b.bytes), [&](int off, const uint8_t* p, int len) {
                for (int k = 0; k + 4 <= len; k += 4) {
                    uint32_t v; std::memcpy(&v, p + k, 4);
                    const size_t w = word + static_cast<size_t>(off + k) / 4;
                    if (last_[w] == v) continue;
                    last_[w] = v;
                    u32(static_cast<uint32_t>(w)); u32(v); ++n;
                }
            });
            word += b.bytes / 4;
        }
        std::memcpy(out.data() + countAt, &n, 4);
    }
    void note(uint32_t ms, const char* text) {
        const uint32_t n = static_cast<uint32_t>(std::strlen(text));
        tag("NOTE"); u32(ms); u32(n); raw(text, n);
    }
private:
    void raw(const void* p, size_t n) { const auto* b = static_cast<const uint8_t*>(p); out.insert(out.end(), b, b + n); }
    void u32(uint32_t v) { raw(&v, 4); }
    void tag(const char* t) { raw(t, 4); }
    std::vector<Block> blocks_;
    std::vector<uint32_t> last_;
};

}  // namespace parts
}  // namespace wb
