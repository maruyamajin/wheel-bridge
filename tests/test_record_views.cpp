#undef NDEBUG
#include "RecordViews.h"
#include <cassert>
#include <cstdio>
using namespace wb::cam;
static bool near3(Vec a, Vec b, double e = 1e-6) { return length(a - b) < e; }
int main() {
    for (double side : {-0.37, 0.40, 0.0, -0.01})                       // left- and right-hand drive, a middle seat
        for (int v = 1; v <= kRecordCount; ++v) {
            const Vec e{side, -0.19, 0.75};
            const RecordShot s = recordShot(v, e, {});
            assert(cabinEye(s.eye) && std::isfinite(length(s.target)) && length(s.target - s.eye) > 0.3 && s.fov > 20 && s.fov < 100);
            assert(std::fabs(s.eye.x) < 0.75 && s.eye.z < e.z + 0.12 && s.eye.z > e.z - 0.6);         // under the roof, over the floor
            if (std::fabs(side) > 0.2) {                                // the other side drives: everything mirrored
                const RecordShot m = recordShot(v, {-e.x, e.y, e.z}, {});
                assert(near3(m.eye, {-s.eye.x, s.eye.y, s.eye.z}) && near3(m.target, {-s.target.x, s.target.y, s.target.z}));
            }
            RecordAdjust a; a.forward = 10; const RecordShot f = recordShot(v, e, a);                  // toward what it looks at
            assert(std::fabs(length(f.eye - s.eye) - 0.10) < 1e-9 && dot(f.eye - s.eye, s.target - s.eye) > 0);
            assert(near3(unit(f.target - f.eye), unit(s.target - s.eye), 1e-9));
            a = {}; a.turn = 10; a.up = 5; a.zoom = 5; const RecordShot t = recordShot(v, e, a);
            const Vec d0 = unit(s.target - s.eye), d1 = unit(t.target - t.eye);
            assert(d0.x * d1.y - d0.y * d1.x < 0);                      // to the right
            assert(std::fabs(t.eye.z - s.eye.z - 0.05) < 1e-9 && t.fov == s.fov - 5);
            a = {}; a.tilt = 10; assert(unit(recordShot(v, e, a).target - recordShot(v, e, a).eye).z > d0.z);
        }
    const Vec e{-0.37, -0.19, 0.75};
    assert(recordShot(1, e, {}).eye.x > 0.3 && recordShot(1, e, {}).target.x < 0);                      // from the passenger, at the driver
    assert(recordShot(4, e, {}).target.y < recordShot(4, e, {}).eye.y);                                 // the face: looking back
    assert(RecordAdjust{}.none());
    std::puts("record_views ok");
}
