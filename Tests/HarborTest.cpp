#include "../Source/JinaloxIsland/HarborData.h"
#include "../Source/JinaloxIsland/IslandRules.h"
#include <cassert>
#include <string>
#include <fstream>
#include <iterator>
#include <iostream>
int main(){
    int total=0;
    for(std::string name:{"Casa00","Casa01","Casa03","Campanile","Beacon"}){
        std::ifstream f("Content/HarborData/"+name+".jih",std::ios::binary);
        std::vector<unsigned char> raw((std::istreambuf_iterator<char>(f)),{});
        Cape::HarborMesh mesh;
        assert(Cape::DecodeHarbor(raw.data(),raw.size(),mesh));
        for(const auto& section:mesh){
            total+=int(section.indices.size()/3);
            // Unreal front faces have clockwise indices when seen from outside.
            for(std::size_t i=0;i<section.indices.size();i+=3){
                auto a=section.vertices[section.indices[i]];
                auto b=section.vertices[section.indices[i+1]];
                auto c=section.vertices[section.indices[i+2]];
                double u=b.x-a.x,v=b.y-a.y,w=b.z-a.z;
                double x=c.x-a.x,y=c.y-a.y,z=c.z-a.z;
                assert((v*z-w*y)*(a.nx+b.nx+c.nx)+(w*x-u*z)*(a.ny+b.ny+c.ny)
                     +(u*y-v*x)*(a.nz+b.nz+c.nz)<0);
            }
        }
        int top=-32000;
        for(auto& s:mesh)for(auto v:s.vertices)top=std::max(top,v.z);
        assert(top>7000 && top<24000);
        if(name=="Campanile")assert(top==23120);
        for(auto bytes:{std::size_t(0),raw.size()/2,raw.size()-1})
            assert(!Cape::DecodeHarbor(raw.data(),bytes,mesh));
        raw.back()=255; raw[raw.size()-2]=255;
        assert(!Cape::DecodeHarbor(raw.data(),raw.size(),mesh));
    }
    assert(total==71392);
    for(int j=-460;j<=460;j++){
        double c=std::cos(.001*j),s=std::sin(.001*j);
        for(double r:{141.,145.,155.,160.})assert(std::abs(Cape::hill(r*c,r*s)-3.2)<1e-6);
        assert(Cape::hill(165*c,165*s)<0);
    }
    for(int i=0;i<3600;i++){
        double a=i*Cape::Pi/1800.,x=155*std::cos(a),y=155*std::sin(a);
        Cape::KeepOutOfHarborWalls(x,y);
        assert(std::abs(std::hypot(x,y)-155)<1e-7);
    }
    for(int j=-7;j<=7;j++){
        double a=Cape::HouseStep*j,x=std::cos(a)*Cape::HouseRadius,y=std::sin(a)*Cape::HouseRadius;
        Cape::KeepOutOfHarborWalls(x,y);
        double u=x*std::cos(a)+y*std::sin(a)-Cape::HouseRadius;
        double v=-x*std::sin(a)+y*std::cos(a);
        assert(std::abs(u)>2.49 || std::abs(v)>2.49);
    }
    double x=174.,y=0.;
    Cape::KeepOutOfHarborWalls(x,y);
    assert(x==161.4 && y==0.);
    x=0.; y=Cape::BeaconY;
    Cape::KeepOutOfHarborWalls(x,y);
    assert(std::hypot(x,y-Cape::BeaconY)>=3.);
    std::cout<<total<<" triangles, quay, ring and footprint tests passed\n";
}
