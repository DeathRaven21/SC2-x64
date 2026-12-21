#include "bvser.h"
#include "../userbounds_fixture.h"

using namespace bvser32;
using namespace floats;
struct Box { gpg::Vector3 center,axis[3],extent; };

static void Check(const picking::Sample& t) {
    alignas(16) U raw[0x1c4/4]{},bp[0x444/4]{},render[0xb0/4]{},
                  mesh[0x40/4]{},lod[0x30/4]{},scm[0x54/4]{};
    U e=P(raw),first=P(lod);
    if (t.blueprint) Word(e+0x1ac)=P(bp);
    if (t.mode) Word(e+0x2c)=P(render);
    Word(P(render)+0x20)=P(mesh);
    Word(P(mesh)+0x30)=P(&first);
    Word(P(mesh)+0x34)=P(&first)+(t.mode>1?4:0);
    if (t.mode>2) Word(P(lod)+0x24)=P(scm);
    std::memcpy(scm+0x34/4,&t.mesh,24);
    auto scale=t.scale;
    if (t.blueprint && (t.mode&1)) {
        Word(e+0x1c0)=0x13a09e4;
        Word(P(bp)+0x440)=Bits(t.scale.z);
        float s=float(CallF(0xab5440,{0,e}));
        scale={s,s,s};
    }
    Print(scale);
    std::memcpy(render+0x38/4,&scale,12);
    const float brackets[]{9,7,8,-4,12,-11};
    std::memcpy(bp+0x10c/4,brackets,sizeof brackets);
    std::memcpy(bp+0x128/4,&t.size,12);
    std::memcpy(bp+0x134/4,&t.offset,12);
    std::memcpy(raw+0x70/4,&t.current,28);
    std::memcpy(raw+0x8c/4,&t.previous,28);
    Word(e+0xa8)=Bits(t.rate);
    Word(e+0x1a0)=Bits(-1.f);
    Box box{};
    Call(0xaac9f0,{e},{P(&box),Bits(t.fraction)});
    Print(box);
    Print(Word(e+0x1a0));
    Call(0xaacb40,{0,0,0,0,P(&box),e},{Bits(t.fraction)});
    Print(box);
    gpg::AxisAlignedBox world{};
    Call(0x49b710,{0,P(&box),0,0,P(&world)});
    Print(world);
    picking::Pose pose{};
    for (U f:{Bits(t.fraction),Bits(.5f),Word(e+0x1a0),Bits(1.f)}) {
        Call(0xaaba30,{0,0,0,0,e,P(&pose),0,f});
        Print(pose);
        Print(Word(e+0x1a0));
    }
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    Redirect();
    Call(0x10671e0);
    Call(0x10647a0);
    return picking::Run(argc,argv,Check);
}
