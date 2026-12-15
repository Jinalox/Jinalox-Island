#pragma once
#include "HarborLayout.h"
#include <cmath>
#include <algorithm>
// Units are metres. Positive travel on the ring heads from the pier to the beacon.
namespace Cape {
constexpr double Pi=3.141592653589793, Road=155., Limit=209.;
inline double coast(double a){return 225.+8.*std::sin(5.*a)+6.*std::cos(9.*a);}
inline double hill(double x,double y){
 double r=std::hypot(x,y),a=std::atan2(y,x);
 double rise=std::clamp((coast(a)-r)/42.,0.,1.);
 double ridge=39.*std::exp(-((x+34)*(x+34)+y*y)/5500.);
 double roll=4.+2.8*std::cos(a*3.)+1.7*std::sin(a*5.);
 double ground=5.+ridge+roll*std::min(r/85.,1.)+1.1*std::sin(x*.066)*std::cos(y*.07);
 double blend=std::clamp((std::abs(r-Road)-4.)/14.,0.,1.);
 return HarborSurface(x,y,r,-1.8+rise*(1.8+blend*ground+(1.-blend)*(5.+roll)));
}
struct Progress{
 int stamps=0,gate=-1;
 double elapsed=0,best=0;
 void collect(int i){if(i>=0&&i<4)stamps|=1<<i;}
 void start(){gate=1;elapsed=0;}
 void tick(double dt,int nearby){
  if(gate<1)return;
  elapsed+=dt;
  if(nearby==gate%12){
   if(++gate==13){if(best==0||elapsed<best)best=elapsed; gate=-1;}
  }
 }
};
}
