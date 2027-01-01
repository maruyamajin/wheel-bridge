#pragma once
#include "Camera.h"
#include "LookAround.h"

namespace wb::mirror {
enum Check { Off, Left, Centre, Right };
struct Options {
    bool wheel=false, rear=true;
    double left=43, right=58, tilt=-7, centre=19, up=10, glassFov=36;
    double rearFov=64, width=120, setback=300, outward=12;
};
// Wheel look-back, shoulder combinations, diagonals and stick retain priority.
inline Check select(bool allowed, bool keys, bool left, bool centre, bool right,
                    bool wheel, look::Held h, bool both, bool stick) {
    if(!allowed || h.back || h.front || stick) return Off;
    if(keys && (left || centre || right)) {
        if(int(left)+int(centre)+int(right)!=1) return Off;
        return left ? Left : right ? Right : Centre;
    }
    if(!wheel) return Off;
    return both ? Centre : h.side>0 ? Left : h.side<0 ? Right : Off;
}
struct Shot { cam::Vec eye; cam::Euler angles; double fov; };
// A real rear-facing view, not a horizontally flipped reflection. No second render.
inline Shot make(Check check, const Options& o, cam::Vec seat) {
    const int side=check==Left ? -1 : check==Right ? 1 : 0;
    if(o.rear){
        const double z=std::clamp(seat.z,.35,1.65);
        return {{side*o.width*.01,side ? seat.y+.22 : -o.setback*.01, z+(side ? -.1 : .22)},
                {-6.,0.,180.+side*o.outward},o.rearFov};
    }
    // Aim for the glass from the normal seat, without changing any vehicle parts.
    const double yaw=side<0?o.left:side>0?-o.right:(seat.x>0?o.centre:-o.centre);
    return {seat,{side?o.tilt:o.up,0.,yaw},o.glassFov};
}
}
