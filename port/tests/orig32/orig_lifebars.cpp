#include "bvser.h"
#include "prim_batch.h"
#include "../lifebars_fixture.h"
#include <cstring>

namespace lifebars {
using floats::Bits;
using bvser32::Word;
static U bound;
static void __stdcall Bind(U texture) {
    if (texture!=bound) std::abort();
}
static void Check(const Sample& t) {
    alignas(16) U raw[0x700/4]{},bp[0x200/4]{},record[13]{},context[10]{},
                  user[0x600/4]{},camera[0x564/4]{};
    prim32::Geometry batch;
    batch.Reserve();
    raw[0]=t.unit?0x13a094c:0x139f18c;
    raw[0x64/4]=Bits(t.health);
    raw[0x68/4]=Bits(t.maximum);
    std::memcpy(raw+0x254/4,t.gauges.data(),16);
    bp[0x100/4]=Bits(t.offset);
    bp[0x104/4]=Bits(t.width);
    bp[0x108/4]=Bits(t.height);
    record[0]=P(raw);
    record[1]=P(bp);
    std::memcpy(record+2,&t.position,12);
    user[0x474/4]=U(t.tick);
    std::memcpy(camera+0x544/4,&t.pixel,16);
    std::memcpy(camera+0x1c/4,t.projection,64);
    std::memcpy(camera+0x5c/4,t.view,64);
    context[2]=Bits(t.viewport[0]);
    context[3]=Bits(t.viewport[1]);
    context[4]=P(user);
    context[5]=P(&batch);
    context[6]=P(camera);
    context[7]=Bits(t.fraction);
    bound=P(context+8);
    float out[2]{};
    Call(0xa604b0,{},{P(out),P(record),P(context)});
    Result(out[0],out[1],batch.topology,batch.vertices.start,batch.vertices.size(),
           batch.indices.start,batch.indices.size());
    batch.Cleanup();
}
} // namespace lifebars

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x43a9d0,reinterpret_cast<void*>(lifebars::Bind));
    return lifebars::Run(argc,argv,lifebars::Check);
}
