#pragma once

// Road feel (0.9): the car's vertical motion, sampled on its own clock.
//
// The vertical speed used to be read only when the car's heading changed (or
// every 50 ms): on a straight a one-frame kerb hit could fall between two
// readings, or be spread over 50 ms and miss the bump threshold (Codex
// handoff: 0 of 60 one-frame pulses caught at a fixed heading, 60 of 60 when
// turning). Here a sample is taken whenever the game's physics has produced a
// new vertical speed, timed with the high-resolution clock, whatever the
// heading does. Pure logic, tested in tests/test_road.cpp.

#include "WheelMapping.h"
#include <algorithm>
#include <cmath>

namespace wb {
namespace road {

struct VerticalSampler {
    double lastT = 0.0;
    float lastVz = 0.0f;
    bool have = false;
    double bounce = 0.0;   // |change of vertical speed| per 60 Hz step, smoothed over ~0.25 s

    struct Out {
        bool sample = false;   // a new physics reading this call
        double accel = 0.0;    // vertical acceleration over it (m/s^2)
        double dt = 0.0;
    };

    void reset() { *this = VerticalSampler{}; }

    // t: seconds (high resolution); vz: vertical speed (m/s); valid: a good
    // reading. Call every script tick; frames where the physics has not moved
    // (the same vz) wait, up to 50 ms.
    Out step(double t, float vz, bool valid) {
        Out o;
        if (!valid || !std::isfinite(t) || !std::isfinite(vz)) { reset(); return o; }    // lost: start over, no spike after
        if (!have) { have = true; lastT = t; lastVz = vz; return o; }
        const double dt = t - lastT;
        if (dt < 0) { reset(); return o; }
        if (dt < 0.004) return o;                                          // too close to time (or the same instant)
        if (dt > 0.10) { lastT = t; lastVz = vz; bounce = 0.0; return o; } // a long gap (pause, loading): start over
        if (vz == lastVz && dt < 0.05) return o;                           // no new physics yet
        o.sample = true;
        o.dt = dt;
        // A change seen across a long frame (30 FPS: 33 ms) counts as one
        // 60 Hz step's worth, like the bounce below: otherwise a kerb hit
        // the physics made in one step reads at half its size at 30 FPS and
        // misses the bump threshold. At 60 Hz and faster it is the real rate.
        o.accel = (vz - lastVz) / std::min(dt, 1.0 / 60.0);
        bounce += (std::fabs(vz - lastVz) * std::min(1.0, 0.0167 / dt) - bounce) * (1.0 - std::exp(-dt / 0.25));
        lastT = t;
        lastVz = vz;
        return o;
    }
};

}  // namespace road
}  // namespace wb

// Four contact loads in newtons. Only a scalar texture cue, never steering torque.
// Changes shared by all wheels survive. Pure pitch/roll transfer cancels.
// Keep the signed differences for offline identification, not for wheel direction.
namespace wb::road {
struct Contact {
    double prev[4]{}, mean[4]{};
    double first=0, last=0, level=0, frontDiff=0, rearDiff=0;
    bool have=false;
    void reset() { *this={}; }
    double step(double t,const double* load,double speed) {
        if (!load || !std::isfinite(t) || !std::isfinite(speed) || std::abs(speed)<1.) {
            reset(); return 0;
        }
        double total=0;
        bool changed=false;
        for (int i=0;i<4;++i) {
            if (!std::isfinite(load[i]) || load[i]<250 || load[i]>60000) { reset(); return 0; }
            total+=load[i];
            changed |= load[i]!=prev[i];
        }
        if (total<3000 || total>80000) { reset(); return 0; }
        const double dt=t-last;
        if (!have || dt<0 || dt>.09) {
            reset(); first=last=t; have=true;
            for (int i=0;i<4;++i) prev[i]=mean[i]=load[i];
            return 0;
        }
        const double fade=std::clamp((std::abs(speed)-1.)/5.,0.,1.);
        if (dt<.004) return level*fade;
        // Frozen readings cannot sustain vibration. Keep the last physics timestamp.
        if (!changed && dt<.05) return level*fade*std::exp(-dt/.095);
        last=t;
        double delta[4]{}, base=0;
        for (int i=0;i<4;++i) {
            base+=mean[i];
            delta[i]=load[i]-prev[i];
            prev[i]=load[i];
            mean[i]+=(load[i]-mean[i])*(1.-std::exp(-dt/.35));
        }
        const double front=delta[0]+delta[1],rear=delta[2]+delta[3];
        const double norm=4./base;
        frontDiff=(delta[0]-delta[1])*norm;
        rearDiff=(delta[2]-delta[3])*norm;
        // Common vertical motion and diagonal articulation. Cancel fore/aft
        // transfer under braking, and left/right transfer in a steady turn.
        const double heave=std::abs(front+rear)*norm*.25;
        const double warp=std::abs(frontDiff-rearDiff)*.25;
        const double activity=(heave+.65*warp)*std::clamp(1./(60.*dt),.5,2.);
        const double target=std::clamp((activity-.018)*2.2,0.,.60);
        const double warm=std::clamp((t-first-.12)/.18,0.,1.);
        level+=(target*warm-level)*(1.-std::exp(-dt/(target>level?.025:.095)));
        if (level<.0001) level=0;
        return level*fade;
    }
};

struct Model {
    VerticalSampler body;
    Contact contact;
    double last=0, texture=0, detail=0, bump=0;
    void reset() { *this={}; }
    void step(double t,float vz,double speed,const double* load,double gain,bool active) {
        if (!active || !std::isfinite(t) || !std::isfinite(vz) || !std::isfinite(speed) ||
            std::abs(speed)<.5) { reset(); return; }
        if (t<last || t-last>.1) reset();
        last=t;
        const auto sample=body.step(t,vz,true);
        bump=sample.sample ? wb::bumpJolt(sample.accel) : 0.;
        const double bodyLevel=wb::roadRoughness(body.bounce);
        detail=contact.step(t,load,speed)*std::clamp(gain,0.,1.);
        texture=std::max(bodyLevel,detail);
    }
};
} // namespace wb::road
