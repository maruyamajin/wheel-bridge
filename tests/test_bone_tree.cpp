#include "../src/BoneTree.h"
#include <cstdio>
using namespace wb;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++fails; } } while (0)
static std::vector<uint8_t> ram(1 << 20); constexpr uint64_t kBase = 0x200000000ull;
static bool rd(uint64_t a, void* o, size_t n, void*) { if (a < kBase || a + n > kBase + ram.size()) return false; std::memcpy(o, ram.data() + (a - kBase), n); return true; }
int main() {
    const link::Mem m{&rd, nullptr}; const int N = 300; std::vector<int> par(N, -1);
    for (int i = 1; i < N; ++i) par[i] = i < 10 ? i - 1 : (i * 7919) % i;
    std::vector<std::pair<int, int>> pairs; for (int i = 20; i < 40; ++i) pairs.push_back({i, par[i]});
    auto put = [&](uint64_t a, const void* p, size_t n) { std::memcpy(ram.data() + (a - kBase), p, n); };
    for (int way = 0; way < 5; ++way) {
        for (size_t i = 0; i < ram.size(); ++i) ram[i] = static_cast<uint8_t>(i * 31 + 7);
        tree::Part p{kBase + 0x1000, kBase + 0x4000, static_cast<uint32_t>(N)}; const uint64_t list = kBase + 0x40000;
        std::vector<uint8_t> z(0x70, 0); put(p.object, z.data(), z.size()); put(p.object + 0x28, &p.records, 8); if (way >= 2) put(p.object + 0x40, &list, 8);
        for (int i = 0; i < N; ++i) { const int32_t v = par[i]; const uint16_t w = static_cast<uint16_t>(v);
            if (way == 0) put(p.records + i * 0x50 + 0x3A, &w, 2); if (way == 1) put(p.records + i * 0x50 + 0x40, &v, 4); if (way == 2) put(list + i * 2, &w, 2); if (way == 3) put(list + i * 12 + 6, &w, 2); }
        const auto f = tree::find(m, p, pairs); CHECK(!!f == (way < 4));                       // the last: nowhere, so nothing is claimed
        const auto v = tree::parents(m, p, f); if (way < 4) for (int i = 0; i < N; ++i) CHECK(v[i] == par[i]);
        if (way == 0) { CHECK(tree::upTo(v, 9, {3, 5}) == 1); CHECK(tree::upTo(v, 9, {3}) == 0); CHECK(tree::upTo(v, 2, {5}) == -1); }
        CHECK(!tree::find(m, p, {pairs.begin(), pairs.begin() + 3}));
    }
    if (!fails) std::puts("ok bone tree");
    return fails != 0;
}
