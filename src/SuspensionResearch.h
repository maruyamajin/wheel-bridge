#pragma once
#include "WheelLink.h"
#include <cstdio>
#include <string>

// Candidate layout for build 1.0.2.1. See docs/SUSPENSION.md for provenance.
// Independent read-only sampler. No published state feeds steering or FFB.
namespace wb::susp {
enum Status { skipped, unverified, missing, invalid, changed, sampled };
struct Wheel {
    float depth;
    unsigned material, offroad, hit;
};
struct Frame {
    Status status;
    Wheel wheels[4];
};
inline Frame sample(const link::Mem& mem, uint64_t owner, uint64_t gearbox, int ownerOff) {
    // The existing tyre object's gearbox is at +2a8. Its origin is 2e30
    // bytes into the candidate simulation object. Never assume this for other layouts.
    if (ownerOff!=0x2a8 || !link::plausiblePtr(owner) || owner<0x12e30 ||
        !link::plausiblePtr(gearbox)) return {unverified,{}};
    const auto list = owner - 0x2e30 + 0x2f8;
    uint64_t held=0, addresses[4]{}, check[4]{};
    if (!mem.get(owner+0x2a8,&held,sizeof held) || held!=gearbox) return {unverified,{}};
    if (!mem.get(list,addresses,sizeof addresses)) return {missing,{}};
    Frame f{sampled,{}};
    for (int i=0;i<4;++i) {
        const auto w=addresses[i];
        if (!link::plausiblePtr(w) || (w&7)) return {invalid,{}};
        for (int j=0;j<i;++j) if (addresses[j]==w) return {invalid,{}};
        unsigned char block[0xc0]{};
        if (!mem.get(w+0x80,block,sizeof block)) return {missing,{}};
        auto& v=f.wheels[i];
        std::memcpy(&v.depth,block+4,4);
        std::memcpy(&v.hit,block+0x20,4);
        uint16_t material=0;
        std::memcpy(&material,block+0xa8,2);
        v.material=material;
        v.offroad=block[0xbc];
        if (!std::isfinite(v.depth) || v.depth<0 || v.depth>1.0f) return {invalid,{}};
    }
    if (!mem.get(list,check,sizeof check) || std::memcmp(check,addresses,sizeof check) ||
        !mem.get(owner+0x2a8,&held,sizeof held) || held!=gearbox) return {changed,{}};
    return f;
}
inline void header(std::string& csv) {
    csv+=",susp_status";
    for (int i=0;i<4;++i) {
        const auto n=std::to_string(i);
        csv+=",depth"+n+"_m,material"+n+",offroad"+n+",hit"+n;
    }
}
inline void append(std::string& csv,const Frame& f) {
    csv+=","+std::to_string(int(f.status));
    for (const auto& w:f.wheels) {
        if (f.status!=sampled) { csv+=",-1,-1,-1,-1"; continue; }
        char buf[96];
        std::snprintf(buf,sizeof buf,",%.6f,%u,%u,%u",double(w.depth),w.material,w.offroad,w.hit);
        csv+=buf;
    }
}
}
