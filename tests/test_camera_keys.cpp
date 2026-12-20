#include "CameraKeys.h"
#include <cstdio>
using namespace wb::cam;
#define CHECK(x) do {if(!(x)){std::printf("camera keys failed at %d\n",__LINE__);return 1;}}while(0)
int main(){
    CycleConfig cfg;
    Bindings bind{36,23,72,22};
    CameraKeys camera;
    int buttons[128]{};
    auto poll=[&](bool active=true,int back=4,int start=6){
        return camera.step(cfg,bind,back,start,active,[&](int id){return buttons[id];});
    };
    buttons[36]=1;
    CHECK(!poll().pressed);
    buttons[36]=0;poll();
    buttons[36]=1;auto out=poll();
    CHECK(out.mode==kCockpit && out.pressed && !out.back && !out.start);
    CHECK(!poll().pressed);
    buttons[36]=0;poll();buttons[36]=1;out=poll();
    CHECK(out.mode==kGame && !out.back && !out.start);
    buttons[36]=0;poll();
    buttons[23]=1;CHECK(poll().mode==kCockpit);
    buttons[23]=0;poll();buttons[72]=1;CHECK(!poll().pressed);
    cfg.headTracking=true;CHECK(!poll().pressed);
    buttons[72]=0;poll();buttons[72]=1;CHECK(poll().mode==kTracked);
    buttons[72]=0;poll();buttons[22]=1;out=poll();
    CHECK(out.mode==kGame && !out.back && !out.start);
    buttons[22]=0;poll();
    buttons[6]=1;out=poll();CHECK(out.start && !out.pressed && !out.back);
    CHECK(!poll(false).start && !poll().start);
    buttons[6]=0;poll();buttons[4]=1;out=poll();
    CHECK(out.back && out.pressed && !out.start);CHECK(poll().back && !poll().pressed);
    buttons[4]=0;poll();
    buttons[36]=1;CHECK(!poll(false).pressed);CHECK(!poll().pressed);
    buttons[36]=0;poll(true,36,36);
    for(int i=0;i<6;i++){
        buttons[36]=1;out=poll(true,36,36);
        CHECK(out.pressed && !out.start && !out.back && out.mode==(i+1)%3);
        buttons[36]=0;poll(true,36,36);
    }
    buttons[72]=-1;poll();buttons[72]=1;CHECK(!poll().pressed);
    bind.next=24;buttons[24]=1;CHECK(!poll().pressed);
    cfg.enabled=false;buttons[24]=0;poll();buttons[24]=1;CHECK(!poll().pressed);
    std::puts("Camera bindings, hold, menu, remap, conflict and reconnect tests passed");
}
