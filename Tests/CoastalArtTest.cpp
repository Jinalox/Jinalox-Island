#include "../Source/JinaloxIsland/CoastalArt.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <iomanip>
using namespace Cape::Marine;

// Append the same untransformed meshes used in the game for offline art inspection.
static void inspect(const Mesh& mesh,bool horizontal,std::ofstream& out){
    assert(!mesh.empty());
    for(const Face& f:mesh){
        auto n=normal(f);
        assert(n.x*n.x+n.y*n.y+n.z*n.z>1.e-14);
        if(horizontal)assert(n.z>0.);
        for(auto v:{f.a,f.b,f.c}){
            assert(std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z));
            if(!horizontal)assert(std::hypot(v.x,v.y)<4. && v.z<10.);
        }
    }
    if(out.is_open()){
        out<<mesh.size()<<'\n';
        for(const Face& f:mesh){
            out<<f.paint;
            for(auto v:{f.a,f.b,f.c})out<<' '<<v.x<<' '<<v.y<<' '<<v.z;
            out<<'\n';
        }
    }
}
int main(int argc,char** argv){
    std::ofstream out;
    if(argc==2){
        out.open(argv[1]);
        assert(out.is_open());
        out<<std::setprecision(12);
    }
    auto sea=ocean();
    inspect(sea,true,out);
    inspect(glints(),true,out);
    assert(sea.size()>=14*Sectors);
    for(int i=0;i<Sectors;++i){
        const double a=2.*Cape::Pi*i/Sectors;
        const double r=shoreline(a);
        assert(r>Cape::Road+6. && r<245.);
        assert(Cape::hill(r*std::cos(a),r*std::sin(a))<=0.);
        assert(Cape::hill((r-.002)*std::cos(a),(r-.002)*std::sin(a))>0.);
    }
    for(int i=0;i<FleetSize;++i){
        inspect(cutter(i),false,out);
        for(int k=0;k<900;++k){
            const double t=k/15.;
            auto p=mooring(i,t);
            assert(std::abs(p.location.z-tide(t))<.073);
            assert(std::abs(p.pitch)<1.11 && std::abs(p.roll)<2.81);
            for(int j=0;j<i;++j){
                auto q=mooring(j,t);
                assert(std::hypot(q.location.x-p.location.x,q.location.y-p.location.y)>8.);
            }
            for(int j=0;j<12;++j){
                double a=j*Cape::Pi/6.;
                assert(Cape::hill(p.location.x+4.*std::cos(a),p.location.y+4.*std::sin(a))<-.5);
            }
        }
        auto p=mooring(i,0.);
        if(out.is_open())out<<p.location.x<<' '<<p.location.y<<' '<<p.location.z<<' '
                           <<p.yaw<<' '<<p.pitch<<' '<<p.roll<<'\n';
    }
    std::cout<<sea.size()<<" sea faces, "<<Sectors<<" shoreline rays and "<<FleetSize<<" moorings passed\n";
}
