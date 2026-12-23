#pragma once
#include "Camera.h"

namespace wb::cam {
// Direct camera selections are local. Only the legacy Back action may
// forward a game camera press, and only Start may send a pause press.
struct Bindings {
    int next=-1, cockpit=-1, tracked=-1, game=-1, record=-1;
    bool owns(int b) const {
        return b>=0 && (next==b || cockpit==b || tracked==b || game==b || record==b);
    }
};
struct CameraKeys {
    Cycle cycle;
    struct Key {
        int source=-1;
        bool ready=false, held=false;
        bool update(int button,bool down,bool allow) {
            if (button!=source || !allow || button<0) {
                source=button; ready=false; held=false;
            }
            if (!allow || button<0) return false;
            if (!down) { ready=true; held=false; return false; }
            if (!ready || held) return false;
            held=true;
            return true;
        }
    } next,cockpit,tracked,game,record,back,start;
    bool pass=false;
    struct Output { bool back=false,start=false,pressed=false; int mode=kGame; bool record=false; };
    template<class Read>
    Output step(const CycleConfig& cfg,const Bindings& keys,int backId,int startId,
                bool active,Read read) {
        cycle.settle(cfg);
        auto key=[&](Key& k,int id,bool enabled) {
            // A disconnected peripheral must first supply a released sample.
            const int level=id<0 ? -1 : read(id);
            return k.update(id,level>0,active && enabled && level>=0);
        };
        const bool toGame=key(game,keys.game,cfg.enabled);
        const bool toCockpit=key(cockpit,keys.cockpit,cfg.enabled);
        const bool toTracked=key(tracked,keys.tracked,cfg.enabled && cfg.headTracking);
        const bool advance=key(next,keys.next,cfg.enabled);
        const bool film=key(record,keys.record,cfg.enabled);   // the next recording view: over any mode
        const bool legacy=key(back,backId,!keys.owns(backId));
        key(start,startId,!keys.owns(startId) && startId!=backId);
        bool local=toGame||toCockpit||toTracked||advance;
        if (local) {
            if (toGame) cycle.mode=kGame;
            else if (toCockpit) cycle.mode=kCockpit;
            else if (toTracked) cycle.mode=kTracked;
            else if (cycle.mode==kGame) cycle.mode=kCockpit;
            else if (cycle.mode==kCockpit && cfg.headTracking) cycle.mode=kTracked;
            else cycle.mode=kGame;
            cycle.gameLeft=-1;
            pass=false;
        } else if (legacy) pass=cycle.press(cfg);
        if (!back.held) pass=false;
        return {pass && back.held, start.held, local || legacy, cycle.mode, film};
    }
};
} // namespace wb::cam
