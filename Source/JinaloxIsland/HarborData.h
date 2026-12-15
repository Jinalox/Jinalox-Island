#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

// JIH1, little endian. Coordinates are already in Unreal axes. No struct casts
// or unaligned reads. Reject malformed assets before creating any components.
namespace Cape {
struct HarborVertex {
    int x,y,z; // millimetres
    int nx,ny,nz; // signed normal components scaled by 127
};
struct HarborSection {
    std::uint8_t red,green,blue;
    std::vector<HarborVertex> vertices;
    std::vector<int> indices;
};
using HarborMesh=std::vector<HarborSection>;
inline bool DecodeHarbor(const std::uint8_t* p, std::size_t size, HarborMesh& out)
{
    if (!p || size<6 || size>4000000 || p[0]!='J'||p[1]!='I'||p[2]!='H'||p[3]!='1') return false;
    std::size_t cursor=4;
    auto read16=[&](){
        const int n=p[cursor]+256*p[cursor+1];
        cursor+=2;
        return n;
    };
    auto coord=[&](){int v=read16();return v<32768?v:v-65536;};
    auto normal=[&](){int v=p[cursor++];return v<128?v:v-256;};
    const int count=read16();
    if(count<=0 || count>64)return false;
    HarborMesh result(count);
    for(auto& section:result){
        if(size-cursor<9)return false;
        section.red=p[cursor++];
        section.green=p[cursor++];
        section.blue=p[cursor++];
        const int nv=read16();
        const unsigned low=read16();
        const unsigned ni=low+(unsigned(read16())<<16);
        if(nv<3 || !ni || ni%3 || ni>1000000 || size-cursor<9u*nv+2u*ni)return false;
        section.vertices.reserve(nv);
        for(int j=0;j<nv;++j){
            HarborVertex v{coord(),coord(),coord(),normal(),normal(),normal()};
            const int len=v.nx*v.nx+v.ny*v.ny+v.nz*v.nz;
            if(len<15000 || len>17000)return false;
            section.vertices.push_back(v);
        }
        section.indices.reserve(ni);
        for(unsigned j=0;j<ni;++j){
            int index=read16();
            if(index>=nv)return false;
            section.indices.push_back(index);
        }
    }
    if(cursor!=size)return false;
    out.swap(result);
    return true;
}
}
