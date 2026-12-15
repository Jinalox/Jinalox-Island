#pragma once
#include <algorithm>
#include <cmath>

namespace Cape {
constexpr double QuayHeight=3.2;
constexpr double HouseRadius=145.4;
constexpr double HouseStep=.061;
constexpr int TowerSlot=2;
constexpr double BeaconY=188.;
inline double SmoothRamp(double x){
    x=std::clamp(x,0.,1.);
    return x*x*(3.-2.*x);
}
inline double HarborSurface(double x,double y,double r,double natural){
    if(x<80.)return natural;
    // Flatten the front street, then cut a cove so the sea reaches the quay.
    const double theta=std::abs(std::atan2(y,x));
    double weight=SmoothRamp((.60-theta)/.13)*SmoothRamp((r-102.)/35.);
    double target=QuayHeight-5.*SmoothRamp((r-161.)/3.);
    return natural+(target-natural)*weight;
}
inline void KeepOutOfHarborWalls(double& x,double& y){
    double r=std::hypot(x,y);
    if(x>0 && std::abs(std::atan2(y,x))<.475 && r>161.4){
        // Permit approach around either end of the cove, without entering open water.
        x*=161.4/r;
        y*=161.4/r;
    }
    if(x>125. && x<151. && std::abs(y)<75.){
        for(int i=-7;i<=7;++i){
            const double a=i*HouseStep,c=std::cos(a),s=std::sin(a);
            double u=x*c+y*s-HouseRadius,v=-x*s+y*c;
            const double halfDepth=i==TowerSlot?2.55:2.97;
            const double halfWidth=i==TowerSlot?2.55:3.91;
            if(std::abs(u)>=halfDepth || std::abs(v)>=halfWidth)continue;
            if(halfDepth-std::abs(u)<halfWidth-std::abs(v))u=std::copysign(halfDepth,u);
            else v=std::copysign(halfWidth,v);
            x=(HouseRadius+u)*c-v*s;
            y=(HouseRadius+u)*s+v*c;
        }
    }
    const double d=std::hypot(x,y-BeaconY);
    if(d<3.1){
        const double a=std::atan2(y-BeaconY,x);
        x=3.1*std::cos(a);
        y=BeaconY+3.1*std::sin(a);
    }
}
}
