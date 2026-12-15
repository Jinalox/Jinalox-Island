#pragma once
#include "IslandRules.h"
#include <vector>

namespace Cape::Marine {
// Metres, Z up. Outward right-handed faces, reversed once at the Unreal boundary.
struct Point { double x,y,z; };
struct Face { Point a,b,c; unsigned paint; };
using Mesh=std::vector<Face>;
inline Point normal(const Face& f){
    const Point u={f.b.x-f.a.x,f.b.y-f.a.y,f.b.z-f.a.z};
    const Point v={f.c.x-f.a.x,f.c.y-f.a.y,f.c.z-f.a.z};
    return {u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x};
}
inline void quad(Mesh& m,unsigned paint,Point a,Point b,Point c,Point d){
    m.push_back({a,b,c,paint});
    m.push_back({a,c,d,paint});
}

// The shelf follows the height field, including the cut through the eastern bay.
inline double shoreline(double a){
    double lo=Road,hi=245.;
    const double x=std::cos(a),y=std::sin(a);
    for(int k=0;k<16;k++){
        double mid=(lo+hi)*.5;
        if(hill(x*mid,y*mid)>0.)lo=mid;
        else hi=mid;
    }
    return hi;
}
constexpr int Sectors=1440;
struct Ray {
    double angle,shore;
    Point at(double offset,double z=0.)const{
        return {(shore+offset)*std::cos(angle),(shore+offset)*std::sin(angle),z};
    }
    Point edge(int i)const{
        const double ripple=std::sin(angle*91.)+.6*std::cos(angle*32.);
        const double offsets[]={-9.,.65+.17*ripple,3.+.65*ripple,9.+1.7*ripple,
            22.+4.*ripple,48.+8.*ripple,110.+15.*ripple,5000.-shore};
        return at(offsets[i]);
    }
};
inline Mesh ocean(){
    Mesh m;
    m.reserve(16*Sectors);
    const unsigned paints[]={0xD8F7E8,0x7AE2CD,0x46CEBE,0x23B6B8,0x1199AF,0x117EA3,0x11688F};
    Ray first={0.,shoreline(0.)},prev=first;
    for(int i=1;i<=Sectors;i++){
        const double a=2.*Pi*i/Sectors;
        const Ray next=i==Sectors?first:Ray{a,shoreline(a)};
        for(int j=0;j<7;++j)
            quad(m,paints[j],prev.edge(j),prev.edge(j+1),next.edge(j+1),next.edge(j));
        // Broken ribbons above the shallows, interrupted where the cove turns sharply.
        if(std::abs(next.shore-prev.shore)<.8){
            for(int k=0;k<2;++k){
                if(std::sin(73.*a+4.*k)+std::cos(117.*a+.9*k)<.45)continue;
                auto crest=[k](Ray ray,double width){
                    return ray.at(1.9+k*4.+.35*std::sin(108.*ray.angle+k)+width,.022);
                };
                quad(m,0xDEF9EB,crest(prev,0.),crest(prev,.16),crest(next,.16),crest(next,0.));
            }
        }
        prev=next;
    }
    return m;
}

// Short, pointed reflections in the anchorage. A separate layer drifts with the tide.
inline Mesh glints(){
    Mesh m;
    for(int i=0;i<420;++i){
        double a=.445*std::sin(i*27.07);
        double r=165.+std::fmod(i*17.63,57.);
        double x=r*std::cos(a),y=r*std::sin(a);
        double w=.25+.98*std::pow(std::sin(i*5.3),2.);
        quad(m,i%5?0x83E6DB:0xFFF1CA,{x-.065,y,.041},{x,y-w,.041},
            {x+.065,y,.041},{x,y+w,.041});
    }
    return m;
}

constexpr int FleetSize=7;
struct Pose {Point location; double yaw,pitch,roll;};
inline double tide(double seconds){return .045*std::sin(seconds*1.13);}
inline Pose mooring(int slot,double seconds){
    const int i=slot-3;
    const double a=i*.119+.048,r=i%2==0?185.:176.;
    const double phase=seconds*1.57+i*2.31;
    return {{r*std::cos(a),r*std::sin(a),tide(seconds)+.072*std::sin(phase)},
            a*180./Pi+63.+i*11.+2.3*std::sin(.42*phase),
            1.1*std::sin(.88*phase),2.8*std::sin(phase+.7)};
}

constexpr unsigned Linen=0xFFF3D5,Ink=0x163C58,Teak=0xAE603A,Gold=0xFFBE48;
inline Mesh cutter(int slot){
    Mesh m;
    const unsigned colors[]={0xEA5039,0x107A97,0xE89B2A,0xD84639,0x117F7A,0x386595,0xF36D49};
    const unsigned hull=colors[slot];
    // Flared gunwales and a fine bow, with a gold stripe under the cap rail.
    auto plank=[](int s,int row,int sign){
        const double u=s/12.;
        const double width=(.82+.61*std::sin(u*Pi))*(1.-u*u)+.025;
        const double z[]={-.59,.31,.39,.62,.71};
        const double beam[]={.53,.94,.96,1.,1.};
        return Point{7.4*u-3.7,sign*width*beam[row],z[row]+.18*std::pow(u,4)};
    };
    for(int i=0;i<12;++i){
        for(int j=0;j<4;++j){
            unsigned color=j==1?Gold:j==3?Linen:hull;
            quad(m,color,plank(i,j,-1),plank(i+1,j,-1),plank(i+1,j+1,-1),plank(i,j+1,-1));
            quad(m,color,plank(i+1,j,1),plank(i,j,1),plank(i,j+1,1),plank(i+1,j+1,1));
        }
        quad(m,Teak,plank(i,4,-1),plank(i+1,4,-1),plank(i+1,4,1),plank(i,4,1));
    }
    for(int j=0;j<4;++j){
        quad(m,hull,plank(0,j,1),plank(0,j,-1),plank(0,j+1,-1),plank(0,j+1,1));
        quad(m,hull,plank(12,j,-1),plank(12,j,1),plank(12,j+1,1),plank(12,j+1,-1));
    }
    auto block=[&](unsigned paint,double x,double y,double z,double dx,double dy,double dz){
        const Point a{x,y,z},b{x+dx,y,z},c{x+dx,y+dy,z},d{x,y+dy,z};
        const Point e{x,y,z+dz},f{x+dx,y,z+dz},g{x+dx,y+dy,z+dz},h{x,y+dy,z+dz};
        quad(m,paint,a,b,f,e);quad(m,paint,b,c,g,f);quad(m,paint,c,d,h,g);
        quad(m,paint,d,a,e,h);quad(m,paint,e,f,g,h);quad(m,paint,a,d,c,b);
    };
    block(Linen,-1.74,-.7,.68,2.39,1.4,.59);
    block(Ink,-1.57,-.71,.97,2.03,1.42,.2);
    // Mullions, cockpit benches and a raised stern rail.
    for(int i=1;i<3;++i)block(Linen,-1.61+.69*i,-.72,.96,.075,1.44,.23);
    for(int side:{-1,1}){
        block(Linen,-3.43,.69*side-.11,.70,1.59,.22,.22);
        block(Teak,-3.45,.69*side-.13,.92,1.63,.26,.045);
        block(Ink,-3.58,.68*side-.025,.71,.06,.05,.48);
    }
    block(Teak,-3.60,-.74,1.18,.10,1.48,.07);
    // Quartered life ring on the transom.
    auto buoy=[](int i,int j){
        const double a=2.*Pi*i/24.,b=2.*Pi*j/8.;
        const double r=.23+.065*std::cos(b);
        return Point{-3.76-.065*std::sin(b),r*std::cos(a),.44+r*std::sin(a)};
    };
    for(int i=0;i<24;++i)for(int j=0;j<8;++j)
        quad(m,i%6<2?Linen:0xF34620,buoy(i,j),buoy(i,j+1),buoy(i+1,j+1),buoy(i+1,j));
    block(Teak,-1.82,-.75,1.26,2.55,1.5,.09);
    block(Ink,-.05,-.05,1.35,.1,.1,8.1);
    block(Teak,-3.45,-.045,1.52,3.45,.09,.09);
    // Both sides of the cloth get their own normals. Narrow stripes wrap with the sail.
    for(int sign:{-1,1}){
        auto cloth=[sign](int i,int j){
            double u=i/7.,v=j/12.;
            return Point{sign*(.09+u*(1.-.98*v)*3.23),.44*std::sin(Pi*u)*(1.-v),
                         1.67+(sign<0?7.35:6.15)*v};
        };
        for(int i=0;i<7;++i)for(int j=0;j<12;++j){
            Point a=cloth(i,j),b=cloth(i+1,j),c=cloth(i+1,j+1),d=cloth(i,j+1);
            const unsigned paint=(j==2 || j==9)?hull:j==3?Gold:Linen;
            quad(m,paint,a,b,c,d);quad(m,paint,a,d,c,b);
        }
    }
    const Point a{0.,0.,9.45},b{0.,0.,9.08},c{-1.1,.13,9.19};
    m.push_back({a,b,c,hull});m.push_back({c,b,a,hull});
    return m;
}
}
