#include "Session.h"
#include <cstdio>
#include <limits>
#define REQUIRE(c) do {if (!(c)){std::printf("session failure at %d\n",__LINE__);return 1;}}while(0)
int main() {
    for (double hz:{20.,30.,60.,144.,240.}) {
        wb::Session s;
        for(int i=0;i<=10*hz;i++){
            double t=i/hz;
            s.step(t,t<6?5*t:std::max(0.,30.-10*(t-6)),1,true,t>=2,true,t>8,t>6,false,false);
        }
        REQUIRE(s.accelerations==1 && s.stops==1);
        REQUIRE(std::abs(s.sprint-(s.hundred-s.rest)/5)<.001);
        REQUIRE(std::abs(s.stopDistance-(s.hundred*s.hundred-s.rest*s.rest)/20)<.001);
        REQUIRE(std::abs(s.stopSeconds-(s.hundred-s.rest)/10)<.001);
        REQUIRE(std::abs(s.metres-135)<.001 && std::abs(s.elapsed-10)<.001);
        REQUIRE(std::abs(s.limited-2)<.001 && s.segment==1);
        s.step(11,40,1,true,false,false,true,false,false,false);
        REQUIRE(s.segment==2 && s.accelerations==1 && s.limited<2.01);
        s.step(11.01,40,2,true,false,false,false,false,false,false);
        REQUIRE(s.segment==3);
    }
    for(int fault=0;fault<6;++fault) {
        wb::Session s;
        for(int i=0;i<=600;i++){
            bool hit=(i==300);
            s.step(i*.01,hit&&fault==5?std::numeric_limits<double>::quiet_NaN():i*.05,
                hit&&fault==4?3:1,!(hit&&fault==0),false,false,true,hit&&fault==1,hit&&fault==2,hit&&fault==3);
        }
        REQUIRE(!s.accelerations && !s.limited);
    }
    wb::Session s;
    for(int i=0;i<=300;i++) s.step(i*.01,(300-i)*.1,0,true,true,true,false,i!=100,false,false);
    REQUIRE(!s.stops);
    std::puts("Session timers, recording gaps and FFB diagnostics passed");
}
