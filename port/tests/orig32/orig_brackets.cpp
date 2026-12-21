#include "bvser.h"
#include "prim_batch.h"
#include "../brackets_fixture.h"
#include <cstring>

namespace brackets {
using bvser32::Word;
using floats::Bits;
struct Batch : prim32::Geometry {
    Batch() { Reserve(); }
    ~Batch() { Cleanup(); }
};

static void Check(const Sample& t) {
    alignas(16) U raw[0x700/4]{},bp[0x444/4]{},render[0xb0/4]{},
                  mesh[0x40/4]{},lod[0x30/4]{},scm[0x54/4]{},camera[0x564/4]{};
    U e=P(raw),first=P(lod);
    Word(e)=t.unit?0x13a094c:0x139f18c;
    Word(e+0x1c0)=0x13a09e4;
    Word(e+0x1ac)=P(bp);
    Word(e+0x2c)=P(render);
    Word(P(render)+0x20)=P(mesh);
    Word(P(mesh)+0x30)=P(&first);
    Word(P(mesh)+0x34)=P(&first)+4;
    Word(P(lod)+0x24)=P(scm);
    std::memcpy(scm+0x34/4,&t.mesh,24);
    std::memcpy(render+0x38/4,&t.scale,12);
    std::memcpy(bp+0x10c/4,&t.dimensions,12);
    std::memcpy(bp+0x118/4,&t.offset,12);
    bp[0x144/4]=Bits(t.thickness);
    std::memcpy(raw+0x70/4,&t.current,28);
    std::memcpy(raw+0x8c/4,&t.previous,28);
    Word(e+0xa8)=Bits(t.rate);
    Word(e+0x1a0)=Bits(-1.f);
    std::memcpy(camera+0x544/4,&t.pixel,16);
    Word(0x1526884)=Bits(t.fudge);
    Word(0x1526888)=Bits(t.lift);
    Word(0x152688c)=Bits(t.global);
    Word(0x1526890)=Bits(t.pixels);
    Word(0x1526894)=Bits(t.size);
    Word(0x1526898)=t.color;
    *reinterpret_cast<bool*>(0x18ca5b5)=t.circular;
    Word(0x18ca5c4)=Bits(t.turn);
    Batch batch;
    Call(0xa07000,{},{e,P(&batch),P(camera),Bits(t.fraction),Bits(t.highlight)});
    Result(batch.topology,batch.vertices.start,batch.vertices.size(),batch.indices.start,
           batch.indices.size(),floats::FromBits(Word(e+0x1a0)));
}
} // namespace brackets

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x10671e0);
    Call(0x10647a0);
    // The Lua defaults are supplied directly for each test.
    unsigned initialized=1;
    bvser32::Word(0x18ed4ac)=P(&initialized);
    return brackets::Run(argc,argv,brackets::Check);
}