#pragma once
#include <cstdint>
#include <cmath>

namespace wb {
struct Cabin {
    enum { Tick=1, Tock=2, Shift=4, Grind=8 };
    uint64_t phase=0, lastGrind=0, lastShift=0, session=0;
    bool armed=false, signalling=false;
    unsigned step(uint64_t now, uint64_t driver, bool signals, uint64_t grind,
                  double fraction, double threshold) {
        if (!driver || driver != session) {
            *this = {};
            session=driver;
            lastGrind=grind;
            if (!driver) return 0;
        }
        unsigned out=0;
        if (signals && (!signalling || phase!=now/330)) out |= (now/330)%2 ? Tock : Tick;
        phase=now/330;
        signalling=signals;
        if (grind && grind!=lastGrind && now-grind<180) {
            if (!lastGrind || grind-lastGrind>=250) out |= Grind;
            lastGrind=grind;
        }
        if (!std::isfinite(fraction) || fraction<=0) armed=false;
        else if (fraction<threshold-0.045) armed=true;
        else if (armed && fraction>=threshold) {
            armed=false;
            if (!lastShift || now-lastShift>=400) {
                if (!(out & Grind)) out |= Shift;
                lastShift=now;
            }
        }
        return out;
    }
};
}
