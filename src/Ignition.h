#pragma once

#include <cmath>
#include <cstdint>

namespace wb {

// Read the key only after seeing it released in this driver seat. Changing
// bindings, losing input or opening the menu also disarms a held switch.
struct EngineKey {
    uint64_t seat = 0;
    int binding = -1;
    bool armed = false;

    bool sample(uint64_t session, int button, bool down, bool edge) {
        if (session != seat || button != binding) {
            seat = session;
            binding = button;
            armed = false;
        }
        const bool press = armed && edge && down;
        armed = session != 0 && button >= 0 && !down;
        return press;
    }
};

enum class EngineAction { None, Start, Stop, HoldToStop };

// One driver-seat session. Observations can only affect the pedal gate.
// A positive request from this session is required to command the engine.
struct Ignition {
    uint64_t entered = 0, zeroAt = 0, lastZero = 0, started = 0, stopped = 0, holdAt = 0;
    bool off = false, runningSeen = false, rememberedOff = false;

    void enter(uint64_t now, bool parked = false) {
        *this = {};
        entered = now;
        rememberedOff = parked;
    }

    EngineAction tick(uint64_t now, uint64_t sampleAt, float radS, bool stationary,
                      bool stalled, bool press, bool held, bool waking = false) {
        const bool fresh = sampleAt > entered && sampleAt <= now && now - sampleAt < 300 &&
                           std::isfinite(radS) && radS >= 0;
        const bool running = fresh && radS > 30;
        const bool cranking = started && now - started < 1500;
        // Allow revs to coast down after a deliberate stop. Never reissue
        // the stop on a timer, even if the game takes over.
        if (running && (!stopped || now - stopped >= 1000)) {
            runningSeen = true;
            off = false;
            stopped = 0;
        }
        // A single zero, even if sampled by many script ticks, proves
        // nothing. Only infer parked-off during the initial observation.
        if (!fresh || radS > 2 || !stationary || cranking) {
            zeroAt = 0;
        } else {
            lastZero = sampleAt;
            if (!zeroAt) zeroAt = sampleAt;
            else if (!runningSeen && sampleAt >= zeroAt + 150 && now - entered <= 1200) off = true;
        }
        if (off && !stopped && (!stationary || now - lastZero > 1000)) off = false;

        if (!held || stalled || (fresh && !running)) holdAt = 0;
        if (press) {
            if (cranking && !stalled) return EngineAction::None;
            if (stalled || off || (fresh && radS <= 2) || (!fresh && !runningSeen && !started)) {
                started = now;
                stopped = holdAt = zeroAt = 0;
                off = false;
                return EngineAction::Start;
            }
            // Never interpret a tap while taking the seat as "turn off".
            if (fresh && !running) return EngineAction::None;
            if (now - entered < 2000 || waking || !fresh) {
                if (held) holdAt = now;
                return EngineAction::HoldToStop;
            }
        } else if (!holdAt || now - holdAt < 500) {
            return EngineAction::None;
        }
        holdAt = started = 0;
        stopped = now;
        off = true;
        return EngineAction::Stop;
    }

    bool blockPedal(uint64_t now, bool keyOnly, bool stationary, bool stalled) const {
        if (!keyOnly) return false;
        if (stalled || stopped) return true;
        if (!stationary || started || runningSeen) return false;
        return off || now - entered < (rememberedOff ? 1200u : 350u);
    }
};

} // namespace wb
