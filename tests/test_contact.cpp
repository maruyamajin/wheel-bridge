#include "RoadFeel.h"
#include <cstdio>
#include <limits>
#define CHECK(c) do { if(!(c)){ std::printf("Contact failed line %d\n",__LINE__);return 1;} }while(false)
int main(){
    using namespace wb::road;
    const double nan=std::numeric_limits<double>::quiet_NaN();
    for(double hz:{30.,60.,120.,144.,240.}) {
        Model m;
        double l[]={4000.,4000.,4000.,4000.};
        double t=1;
        auto advance=[&](){t+=1/hz;m.step(t,0,18,l,.5,true);};
        for(int i=0;i<hz;++i) {
            const double roll=1200*std::sin(i*8/hz), pitch=800*std::sin(i*4/hz);
            l[0]=4000+roll+pitch; l[1]=4000-roll+pitch;
            l[2]=4000+roll-pitch; l[3]=4000-roll-pitch;
            advance(); CHECK(m.texture<1e-7);
        }
        l[0]+=2000; advance(); CHECK(m.texture>.01 && m.texture<=.30 && m.bump==0);
        for(int i=0;i<hz;++i) advance();
        CHECK(m.texture==0);
        l[0]+=1600; advance(); CHECK(m.detail>.01);
        l[1]=0; advance(); CHECK(m.texture==0);
        l[1]=4500; advance(); CHECK(m.texture==0);
        l[1]=nan; advance(); CHECK(m.texture==0);
        l[1]=4300; advance(); CHECK(m.texture==0);
        m.step(t+.02,2,18,l,1,false); CHECK(!m.texture && !m.bump);
        m.step(t+.04,0,18,l,1,true); CHECK(!m.texture && !m.bump);
        m.step(t+.25,3,18,l,1,true); CHECK(!m.texture && !m.bump);
        m.step(t+.27,0,0,l,1,true); CHECK(!m.texture && !m.bump);
        m.step(t+.29,0,18,nullptr,1,true);
        m.step(t+.31,1.2f,18,nullptr,1,true); CHECK(m.bump>.12 && m.texture>0 && !m.detail);
        m.step(t+.33,0,18,l,0,true); CHECK(!m.detail && m.texture>0);
        m.step(nan,0,18,l,1,true); CHECK(!m.bump && !m.texture);
    }
    std::puts("Contact load tests passed, 30 to 240 Hz");
}
