#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "CityClutch.h"
#include "VehicleCatalog.h"
using namespace wb::city;
int main(){
    using namespace wb::cars;
    assert(key("Futo")==0x4C4015FEB328AF2CULL);
    assert(key("elegy")==0xD3A19CECE719C563ULL);
    Catalog list("missing-catalog-test.txt");
    list.add("Planes|test");list.add("Sports|elegy");list.add("Boats|other|0x1234");
    assert(list.lookup(key("test"))==Kind::excluded && list.lookup(0x1234)==Kind::excluded);
    assert(list.lookup(key("elegy"))==Kind::road && list.lookup(0)==Kind::unknown);
    Observation obs;
    for(int i=0;i<15;i++)assert(!obs.step(100*i,1,i/5+1,false));
    int hits=0;
    for(int i=0;i<20;i++)hits+=obs.step(2000+100*i,1,i/5+1,true);
    assert(hits==1&&!obs.step(4010,2,5,true)&&obs.shifts==0);
    assert(grade(0,.99,.14)>.14 && grade(0,.99,-.14)<-.14);
    assert(!grade(0,0,0)&&!grade(1,0,NAN));
    assert(freeRev(.6,1,.5,0)==.6&&freeRev(.6,.2,.5,.5)==.3);
    Creep idle;
    assert(idle.step(.01,1,.1,0,0,false)>0);
    assert(!idle.step(.01,1,.1,0,.1,false)&&!idle.step(.01,1,.1,.2,0,false));
    TakeUp t;
    assert(t.step(.7,.01,0,false)<.1 && !t.step(0,.01,0,false)&&t.step(.8,.01,5,false)==.8);
    Input in;in.gear=1;in.rad=85;in.gas=.2;
    auto stall=[](Input s,int dt=10){
        Load l;
        for(int i=0;i<4000;i+=dt){
            s.coupling=std::min(1.,i/800.);
            if(l.step(100+i,s))return i;
        }
        return 0;
    };
    assert(!stall(in));
    in.grade=.2;
    for(int dt:{5,16,33,50})assert(std::abs(stall(in,dt)-stall(in))<110&&stall(in,dt)>800);
    in.hill=0;assert(!stall(in));in.hill=1;
    in.forward=-.6;in.speed=.6;assert(stall(in)<1100 && stall(in)>0);
    in.speed=in.forward=0;
    in.gas=.5;assert(!stall(in));in.gas=.2;
    in.gear=0;assert(!stall(in));in.grade=-.2;assert(stall(in));
    in.gear=1;in.grade=0;in.brake=1;assert(stall(in));
    in.brake=0;in.gas=0;assert(stall(in));
    in.speed=15;assert(!stall(in));in.speed=0;
    in.gear=-1;assert(!stall(in));in.gear=1;
    Load l;in.rad=320;l.step(100,in);l.step(110,in);assert(l.reserve>1.9);
    in.coupling=1;assert(!l.step(120,in));assert(l.reserve>.25);
    in.coupling=0;in.rad=90;assert(!l.step(130,in)&&l.reserve==1);
    in.coupling=1;l.step(140,in);assert(l.reserve<.1);
    in.coupling=0;assert(!l.step(200,in)&&l.reserve==1);
    in.coupling=1;l.step(210,in);assert(!l.step(900,in)&&l.reserve==1);
    in.gas=NAN;assert(!l.step(920,in)&&l.last==0);
}
