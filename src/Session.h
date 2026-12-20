#pragma once
#include <algorithm>
#include <cmath>

namespace wb {
// Script-time estimates, with thresholds interpolated between two ticks.
// Close-to-zero gates avoid spurious restarts from stationary speed noise.
struct Session {
    static constexpr double hundred=100./3.6, rest=.5/3.6;
    double last=-1, prev=0, elapsed=0, metres=0, vmax=0, tyreSeconds=0, ffbSeconds=0, limited=0;
    double launch=-1, stopping=-1, brakingMetres=0, sprint=0, stopDistance=0, stopSeconds=0;
    int segment=0, mode=-1, accelerations=0, stops=0;
    bool armed=false;
    void interrupt() {
        last=launch=stopping=-1;
        armed=false;
    }
    void step(double t,double speed,int choice,bool valid,bool tyres,bool ffb,bool clip,
              bool brake,bool reverse,bool impact) {
        if (!valid || !std::isfinite(t) || !std::isfinite(speed) || speed<0 || speed>200) {
            interrupt(); return;
        }
        const double dt=t-last;
        if (last<0 || dt<=0 || dt>.15 || mode!=choice) {
            if (last>=0 && dt==0 && mode==choice) return;
            interrupt(); mode=choice; ++segment;
            armed=speed<=rest; last=t; prev=speed;
            vmax=std::max(vmax,speed);
            return;
        }
        elapsed+=dt;
        metres+=(prev+speed)*dt*.5;
        vmax=std::max(vmax,speed);
        if (tyres) tyreSeconds+=dt;
        if (ffb) { ffbSeconds+=dt; if (clip) limited+=dt; }
        auto crossing=[&](double v){return last+dt*(v-prev)/(speed-prev);};
        if (reverse || impact || std::abs(speed-prev)>25.*dt+.4) {
            launch=stopping=-1; armed=false;
        } else {
            if (armed && prev<=rest && speed>rest) {
                launch=crossing(rest); armed=false;
            }
            if (brake || t-launch>60) launch=-1;
            if (launch>=0 && prev<hundred && speed>=hundred) {
                sprint=crossing(hundred)-launch; ++accelerations; launch=-1;
            }
            if (brake && prev>=hundred && speed<hundred) {
                stopping=crossing(hundred); brakingMetres=0;
            }
            if (stopping>=0) {
                if ((!brake && speed>rest) || speed>=hundred || t-stopping>20) stopping=-1;
                else {
                    const bool done=speed<=rest && prev>rest;
                    const double end=done ? crossing(rest) : t;
                    brakingMetres+=(std::min(prev,hundred)+(done?rest:speed))*.5*(end-std::max(last,stopping));
                    if (done) {
                        stopDistance=brakingMetres; stopSeconds=end-stopping; ++stops; stopping=-1;
                    }
                }
            }
            if (speed<=rest) { armed=true; launch=-1; }
        }
        last=t; prev=speed;
    }
};
}
