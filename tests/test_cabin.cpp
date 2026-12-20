#include "Cabin.h"
#include <cstdio>
#include <limits>
#define CHECK(x) if (!(x)) { std::printf("failed line %d\n",__LINE__); return 1; }
int main(){
    using C=wb::Cabin;
    C c;
    CHECK(c.step(660,1,true,620,.7,.9)==C::Tick)
    CHECK(c.step(680,1,true,620,.91,.9)==C::Shift)
    CHECK(!c.step(690,1,true,620,.92,.9))
    CHECK(c.step(990,1,true,620,.89,.9)==C::Tock)
    CHECK(!c.step(1100,1,true,620,.91,.9))
    CHECK(!c.step(1110,1,false,620,.8,.9))
    CHECK(c.step(1140,1,false,1130,.91,.9)==C::Grind)
    CHECK(!c.step(1150,1,false,1145,.93,.9))
    CHECK(!c.step(1600,1,false,1210,.7,.9))
    CHECK(!c.step(1610,1,false,1210,std::numeric_limits<double>::quiet_NaN(),.9))
    CHECK(!c.step(1620,1,false,1210,.99,.9))
    CHECK(!c.step(1630,1,false,1210,.7,.9))
    CHECK(!c.step(1640,2,false,1635,.95,.9))
    CHECK(!c.step(1650,0,true,1649,.95,.9))
    CHECK(!c.step(1660,2,false,1649,.7,.8))
    CHECK(c.step(1670,2,false,1649,.81,.8)==C::Shift)
    std::puts("Cabin tests passed");
}
