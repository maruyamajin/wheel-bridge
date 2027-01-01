#ifdef NDEBUG
#undef NDEBUG
#endif
#include "MirrorCheck.h"
#include <cassert>
#include <cstdio>
using namespace wb;
int main(){
    using namespace mirror;
    auto side=[](int s,bool b=false,bool f=false){return look::Held{s,b,f};};
    assert(select(true,true,true,false,false,false,{},false,false)==Left);
    assert(select(true,true,false,true,false,false,{},false,false)==Centre);
    assert(select(true,true,false,false,true,false,{},false,false)==Right);
    assert(select(true,true,true,true,false,true,{},false,false)==Off);
    assert(select(false,true,true,false,false,true,side(1),false,false)==Off);
    assert(select(true,false,false,false,false,false,side(1),false,false)==Off);
    assert(select(true,false,false,false,false,true,side(-1),false,false)==Right);
    assert(select(true,false,false,false,false,true,side(1),false,false)==Left);
    assert(select(true,false,false,false,false,true,side(0),true,false)==Centre);
    for(auto h:{side(1,true),side(-1,false,true),side(0,true)})
        assert(select(true,false,false,false,false,true,h,false,false)==Off);
    assert(select(true,true,true,false,false,true,{},false,true)==Off);
    assert(select(true,false,false,false,false,true,{},false,false)==Off);
    Options o;
    for(double x:{-.4,.4})for(auto m:{Left,Centre,Right}){
        cam::Vec seat{x,0,.65};o.rear=true;
        auto a=make(m,o,seat);
        auto f=cam::fromEuler(a.angles).f;
        assert(f.y<-.9 && f.z<0 && a.fov==64);
        if(m==Left)assert(a.eye.x<-1 && f.x<0);
        if(m==Right)assert(a.eye.x>1 && f.x>0);
        if(m==Centre)assert(a.eye.y<-2 && std::abs(f.x)<.001);
        o.rear=false;a=make(m,o,seat);f=cam::fromEuler(a.angles).f;
        assert(cam::length(a.eye-seat)==0 && a.fov==36);
        if(m==Left)assert(f.x<0 && f.z<0);
        if(m==Right)assert(f.x>0 && f.z<0);
        if(m==Centre)assert(f.x*x<0 && f.z>0);
    }
    std::puts("Mirror input arbitration and six shot geometries passed for both seat sides.");
}
