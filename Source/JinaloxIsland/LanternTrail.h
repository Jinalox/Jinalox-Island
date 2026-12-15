#pragma once
#include "IslandRules.h"

namespace Cape {
struct Site { double x,y; };
constexpr int LampCount=3, Summit=1;
constexpr Site Lamps[LampCount]={{-12.,173.},{-45.,6.},{22.,-178.}};
constexpr Site Post={152.,3.};
constexpr double Reach=4.5;
inline double Distance(Site a,Site b){return std::hypot(a.x-b.x,a.y-b.y);}

// Guide departures from the post through the first alley. Aiming straight
// inland would walk into Casa01. Inbound guidance uses the same gap.
constexpr double AlleyAngle=HouseStep*.5;
inline Site Alley(double radius){
    return {radius*std::cos(AlleyAngle),radius*std::sin(AlleyAngle)};
}
inline Site Guide(Site here,Site goal){
    const double r=std::hypot(here.x,here.y);
    const double offset=std::abs(here.y*std::cos(AlleyAngle)-here.x*std::sin(AlleyAngle));
    const bool home=goal.x==Post.x && goal.y==Post.y;
    if(home && r<139. && here.x>80. && std::abs(here.y)<55.)return Alley(140.);
    if(here.x<135. || std::abs(here.y)>25.)return goal;
    if(home){
        if(r<149.5)return offset>.4 && r<142.?Alley(141.):Alley(151.);
    }else if(r>141.){
        return offset>.4 && r>149.?Alley(150.):Alley(140.);
    }
    return goal;
}

struct LanternTrail {
    bool accepted=false,delivered=false;
    int lit=0;

    bool burning(int i)const{return i>=0 && i<LampCount && (lit&(1<<i));}
    bool ready()const{return lit==(1<<LampCount)-1;}
    int count()const{
        int n=0;
        for(int i=0;i<LampCount;++i)if(burning(i))++n;
        return n;
    }
    // The suggested destination never restricts the order of exploration.
    int next(Site here)const{
        int target=-1;
        if(accepted)for(int i=0;i<LampCount;++i){
            if(!burning(i) && (target<0 || Distance(here,Lamps[i])<Distance(here,Lamps[target])))target=i;
        }
        return target;
    }
    bool talk(Site here){
        if(Distance(here,Post)>Reach || delivered)return false;
        if(!accepted)accepted=true;
        else if(ready())delivered=true;
        else return false;
        return true;
    }
    int light(Site here){
        int i=next(here);
        if(i<0 || Distance(here,Lamps[i])>Reach)return -1;
        lit|=1<<i;
        return i;
    }
};

// X decreases toward Meadow. Looking west, left is positive Y.
// Gates use the same coordinates for visuals, traversal and scoring.
constexpr Site StartLine={-45.,0.};
constexpr Site Flags[]={{-60.,2.8},{-77.,-2.8},{-94.,2.8},
                        {-111.,-2.8},{-128.,2.8},{-145.,0.}};
constexpr int FlagCount=sizeof(Flags)/sizeof(Flags[0]);
constexpr double Opening=2.3, Lane=6.6;
constexpr int Penalty=2;
enum class Heat { Idle, Ready, Riding, Finish };
struct Descent {
    Heat phase=Heat::Idle;
    Site pos=StartLine;
    int passed=0,missed=0,streak=0;
    double time=0.,best=0.,speed=0.,side=0.;
    bool active()const{return phase==Heat::Ready || phase==Heat::Riding;}
    double score()const{return time+missed*Penalty;}
    void reset(){
        const double record=best;
        *this=Descent{};
        best=record;
    }
    void stage(){reset();phase=Heat::Ready;}
    void ride(double dt,bool push,int steer,bool brake){
        if(phase==Heat::Ready && push)phase=Heat::Riding;
        if(phase!=Heat::Riding || dt<=0.)return;
        // Small integration steps make acceleration and carving stable at low FPS.
        while(dt>0. && phase==Heat::Riding){
            const double step=std::min(dt,1./120.);
            dt-=step;
            const double grade=std::clamp(hill(pos.x,pos.y)-hill(pos.x-1.,pos.y),0.,.65);
            const double target=brake?6.:12.+6.*grade+.75*std::min(3,streak);
            speed+=(target-speed)*(1.-std::exp(-step*(brake?7.:3.)));
            side+=(std::clamp(steer,-1,1)*10.-side)*(1.-std::exp(-step*9.));
            const Site flag=Flags[passed];
            const Site prev=pos;
            pos.x-=speed*step;
            pos.y=std::clamp(pos.y+side*step,-Lane,Lane);
            time+=step;
            if(pos.x>flag.x)continue;
            const double t=(prev.x-flag.x)/(prev.x-pos.x);
            const double crossing=prev.y+t*(pos.y-prev.y);
            if(std::abs(crossing-flag.y)<=Opening)++streak;
            else {++missed;streak=0;}
            if(++passed==FlagCount){
                time-=step*(1.-t);
                pos={flag.x,crossing};
                phase=Heat::Finish;
                if(!best || score()<best)best=score();
            }
        }
    }
};

// Coasting follows the fall line even after the player lets go of W.
inline double SlopeImpulse(double behind,double ahead){
    return std::clamp((behind-ahead)*.5,-.6,.6)*8.;
}
}
