#pragma once
#include "float_fixture.h"
#include "../include/gpg/Collision.h"
#include <vector>

namespace geo {
using floats::Print;
using Index=unsigned;
using Bytes=std::vector<std::uint8_t>;

template<class T> inline void Append(Bytes& out,const T& v) {
    auto p=reinterpret_cast<const std::uint8_t*>(&v);
    out.insert(out.end(),p,p+sizeof v);
}

template<class Node> void Trace(const Node& n) {
    Print(n.box);
    std::printf("%u,%u %u,%u %u+%u %d%d ",n.renderLeaf,n.collisionLeaf,
                n.minVertex,n.maxVertex,n.firstIndex,n.triangles,bool(n.left),bool(n.right));
    if (n.left) Trace(*n.left);
    if (n.right) Trace(*n.right);
}

struct Case {
    Index render,collision,base,gap,threshold;
    float diagonal;
    Bytes bytes;
    std::vector<Index> indices;
    gpg::Sphere sphere;
    std::vector<gpg::Plane> planes;
    bool reset,append;

    void Build(floats::Random& r,unsigned depth,float low,float high) {
        gpg::AxisAlignedBox box{{low,-50,-40},{high,50,40}};
        bool branch=depth && (r.Next()%5);
        bool left=branch && (r.Next()%5);
        bool right=branch && (!left || (r.Next()%5));
        auto renderLeaf=std::uint8_t(!branch || !(r.Next()%7));
        Append(bytes,box);
        Append(bytes,renderLeaf);
        Append(bytes,std::uint8_t(!branch));
        Append(bytes,r.Next());
        Append(bytes,r.Next());
        unsigned first=unsigned(indices.size())-base;
        Append(bytes,first);
        size_t offset=bytes.size();
        Append(bytes,0u);
        Append(bytes,std::uint8_t(left));
        Append(bytes,std::uint8_t(right));
        if (branch) {
            float middle=(low+high)*.5f;
            if (left) Build(r,depth-1,low,middle);
            if (right) Build(r,depth-1,middle,high);
        } else {
            unsigned count=r.Next()%200,vertex=r.Next()%3000;
            for (unsigned i=0;i<count*3;++i) indices.push_back(vertex+r.Next()%100);
        }
        unsigned triangles=(unsigned(indices.size())-base-first)/3;
        std::memcpy(bytes.data()+offset,&triangles,sizeof triangles);
    }
};

void Test(const Case& c);
inline int Run(int argc,char** argv) {
    int count=argc>1 ? std::atoi(argv[1]) : 1024;
    floats::Random r{0x490fb0};
    for (int i=0;i<count;++i) {
        Case c{};
        c.render=r.Next()%300;
        c.collision=r.Next()%50;
        c.diagonal=r.Value();
        c.base=r.Next()%12;
        c.indices.resize(c.base,~0u);
        c.Build(r,r.Next()%6,-500,500);
        c.gap=r.Next()%1000;
        c.threshold=r.Next()%250;
        c.sphere={{r.Value(),r.Value()*.1f,r.Value()*.1f},float(r.Next()%350)};
        c.planes={{{1,0,0},r.Value()},{{-1,0,0},r.Value()},{{0,1,0},100},
                  {{0,-1,0},100},{{0,0,1},100},{{0,0,-1},100}};
        c.reset=(i&1)!=0;
        c.append=(i&2)!=0;
        switch (i%12) {
        case 0: c.gap=0; c.threshold=0; c.sphere={{},1000}; break;
        case 1: c.gap=1; c.threshold=0; c.sphere={{},1000}; break;
        case 2: c.planes.clear(); break;
        case 3: c.planes.resize(32,{{1,1,0},1}); break;
        case 4: c.planes={{{1,1,0},0},{{-1,1,0},0}}; break;
        case 5: c.planes={{{1,0,0},500},{{-1,0,0},500}}; break;
        case 6: c.planes={{{1,0,0},-500}}; c.sphere={{-501,0,0},1}; break;
        case 7: c.gap=~0u; break;
        default: break;
        }
        Test(c);
    }
    return 0;
}
} // namespace geo
