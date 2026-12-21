#include "orig32.h"
#include "../beamgeom_fixture.h"

namespace beamgeom {
struct Beam {
    float values[44];
    void* textures[2];
    float parameters[2],repeat;
    int blend;
    bool separate;
};
struct Vertex { float values[15]; };
struct Vertices { unsigned proxy; Vertex *first,*last,*end; };
static_assert(sizeof(Beam)==0xcc && sizeof(Vertex)==60);

static void Trace(Vertices& v,unsigned count) {
    Check(Call(0x4c3af0,{P(&v)})==count);
    Vertex *first=nullptr,*last=nullptr;
    Call(0x4c8380,{P(&first),P(&v)});
    Call(0x4c5bc0,{P(&last),P(&v)});
    Check(first==v.first && last==v.last && last==first+count);
    Check(Call(0x4c9ac0,{P(&last),0,P(&first)})==count);
    for (unsigned i=0;i<count;++i) {
        Check(Call(0x4c3b10,{i,0,P(&v)})==P(&v.first[i]));
        Print(first[i]);
    }
}

// Exercise both the inline STL paths and their out-of-line instantiations.
static void CopyVertices(const Vertices& v) {
    auto *first=v.first,*last=first+4;
    for (unsigned f:{0x4cc600,0x4cd000,0x4cd320}) {
        Vertex out[4]{};
        Call(f,{0,0,0,0,0,P(last)},{P(first),P(out)});
        Check(!std::memcmp(out,first,sizeof(out)));
    }
    Vertex back[4]{};
    Call(0x4cc6b0,{0,0,0,0,0,P(first)},{P(last),P(back+4),P(first)});
    Check(!std::memcmp(back,first,sizeof(back)));
    Vertex repeated[4]{};
    Call(0x4cb480,{0,0,2},{P(repeated),P(first)});
    Call(0x4cb910,{0,P(first),P(repeated+2),0,P(repeated+4)});
    for (auto& vertex:repeated) Check(!std::memcmp(&vertex,first,sizeof(vertex)));
    for (unsigned f:{0x4ccdc0,0x4cd1f0}) {
        Vertex out{};
        Call(f,{P(&out),P(first)});
        Check(!std::memcmp(&out,first,sizeof(out)));
    }
}

void Test(const Case& c) {
    Beam beam{};
    std::memcpy(beam.values,c.values,sizeof(c.values));
    std::memcpy(beam.parameters,c.parameters,sizeof(c.parameters));
    beam.repeat=c.repeat;
    beam.separate=c.separate;
    float q[4]{},p[3]{};
    Call(0x51d3a0,{P(q),P(&beam)},{Bits(c.time),P(beam.values+7)});
    Call(0x4cd640,{0,0,0,0,P(beam.values+29),P(&beam)},{P(p)});
    Print(q);
    Print(p);

    Vertices v{};
    Call(0x4c3ab0,{P(&v)});
    if (c.capacity) Call(0x4c5c40,{0,0,0,0,c.capacity,P(&v)});
    Check(Call(0x4c5b90,{0,P(&v)})==c.capacity);
    Call(0x4be0b0,{0,0,0,0,0,P(&beam)},{Bits(c.time),P(&v)});
    Trace(v,4);
    CopyVertices(v);
    Vertex* it=nullptr;
    Call(0x4c5bd0,{0,0,0,0,0,P(&v)},{P(&it),P(v.first+c.index),P(v.first)});
    Check(it==v.first+c.index);
    Call(0x4be0b0,{0,0,0,0,0,P(&beam)},{Bits(c.time),P(&v)});
    Trace(v,9);
    Call(c.separate ? 0x4c3ac0 : 0x4c5c80,{0,0,0,0,P(&v)});
    Check(!v.first && !v.last && !v.end);
}
} // namespace beamgeom

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return beamgeom::Run(argc,argv);
}
