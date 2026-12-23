#include "Camera.h"
#include <cstdio>
using namespace wb::cam;
int run(int plantSign, double dz){
  AxisHold h; double view=-35, aim=0; // looking down 35
  for(int i=0;i<300;i++){ double dt=0.04; double s=h.step(-(aim-view),dt,1.0,0.22,20.0);
    double eff = std::fabs(s)>dz ? (std::fabs(s)-dz)/(1-dz)*std::copysign(1.0,s) : 0; view += plantSign*eff*120*dt; }
  std::printf("plant %d dz %.2f -> view %.2f flips %d kick %.2f\n",plantSign,dz,view,h.flips,h.kick);
  return std::fabs(view)<2.5;
}
int main(){ int ok=run(1,0.1)&run(-1,0.1)&run(1,0.35)&run(-1,0.35); std::puts(ok?"PASS":"FAIL"); return !ok; }
