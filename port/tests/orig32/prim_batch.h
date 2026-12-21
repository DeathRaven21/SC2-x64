#pragma once
#include "orig32.h"
#include <cstddef>
#include "../prim_batch_fixture.h"

namespace prim32 {
using namespace geometry;
struct Vec { float x,y,z; };
struct UV { float u,v; };
struct Vertex { Vec position; U color; UV texCoord; };
struct Matrix { float row[4][4]; };
template<class T> struct Range {
    U proxy=0;
    T *start=nullptr,*end=nullptr,*limit=nullptr;
    unsigned size() const { return start ? unsigned(end-start) : 0; }
};
struct Geometry {
    U storage[12]{};
    Range<Vertex> vertices;
    Range<Index> indices;
    U topology=0;
    U textures[10]{};
    UV bias{},scale{1,1};
    Matrix view{},projection{},combined{};
    bool changed=false,sent=false;
    Geometry() {
        for (int i=0;i<4;++i) view.row[i][i]=projection.row[i][i]=combined.row[i][i]=1;
    }
    void Reserve() {
        Call(0x43d130,{0,P(&vertices)});
        Call(0x43d360,{0,P(&indices)},{12288});
    }
    void Cleanup() {
        Call(0x43d100,{0,0,0,0,P(&vertices)});
        Call(0x43d330,{0,0,0,0,P(&indices)});
    }
    void Trace() const {
        geometry::Trace(topology,vertices.start,vertices.size(),indices.start,indices.size(),
                        &view,&projection,changed);
    }
    void Clear() { vertices.end=vertices.start; indices.end=indices.start; }
};
static_assert(offsetof(Geometry,vertices)==0x30 && offsetof(Geometry,bias)==0x7c &&
              offsetof(Geometry,changed)==0x14c);
} // namespace prim32
