#include "ShiftPoints.h"
#include <cassert>
#include <cstdio>
using namespace wb::shifts;
int main() {
    const double rpm = 1 / 9.5493, red = 7300 * rpm;
    float ratio[7] = {-3.4f, 3.92f, 2.35f, 1.69f, 1.31f, 1.04f, 0.85f}, up[7], down[7];
    const double u[7] = {7300, 7615, 7275, 7165, 7132, 7092, 7300}, d[7] = {7300, 5039, 5246, 5343, 5376, 5416, 7300};   // the Elegy's
    for (int i = 0; i < 7; ++i) { up[i] = float(u[i] * rpm); down[i] = float(d[i] * rpm); }
    const Points p = read(7, 7, ratio, up, down, red);
    assert(p.gears == 6 && std::fabs(p.up[3] * 7300 - 7165) < 1 && std::fabs(p.down[2] * 7300 - 5246) < 1);
    assert(p.light(1) == kEnd && std::fabs(p.light(5) * 7300 - 7092) < 1);      // 1st: to the end, but not past it
    assert(p.light(6) == 0 && p.light(0) == 0 && p.light(-1) == 0 && p.light(40) == 0);   // top gear, reverse, neutral
    // One thing that doesn't fit and none is used.
    assert(!read(7, 6, ratio, up, down, red).gears && !read(2, 2, ratio, up, down, red).gears && !read(14, 14, ratio, up, down, red).gears);
    assert(!read(7, 7, nullptr, up, down, red).gears && !read(7, 7, ratio, up, down, 0).gears && !read(7, 7, ratio, up, down, NAN).gears);
    { float r[7]; std::copy(ratio, ratio + 7, r); r[0] = 3; assert(!read(7, 7, r, up, down, red).gears); r[0] = -3; r[3] = 2.4f; assert(!read(7, 7, r, up, down, red).gears); }
    { float x[7]; std::copy(up, up + 7, x); x[2] = NAN; assert(!read(7, 7, ratio, x, down, red).gears); x[2] = float(red * 2); assert(!read(7, 7, ratio, x, down, red).gears); }
    { float x[7]; std::copy(down, down + 7, x); x[2] = up[2]; assert(!read(7, 7, ratio, up, x, red).gears); }
    std::puts("shift points: the Elegy's gears, top gear, and every kind of reading that doesn't fit passed");
}
