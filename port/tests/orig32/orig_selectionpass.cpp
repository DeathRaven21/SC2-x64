#include "bvser.h"
#include "prim_batch.h"
#include "../selectionpass_fixture.h"
#include <cstring>

namespace indicators {
using bvser32::Word;
using floats::Bits;
static U __cdecl Texture(U out,const char* path,U border) {
    if (border!=1) std::abort();
    std::printf("tex %s ",path);
    Word(out)=P(path);Word(out+4)=0;
    return out;
}
static void __stdcall Technique(U,const char* name) { std::printf("tech %s ",name); }
static void __stdcall Bind(U) { std::printf("bind "); }
static void __cdecl Draw(U e,U,U,float fraction,float scale) {
    if (e) Event(Word(e+0x1a8),fraction,scale);
}
static void __stdcall Flush(U) { std::printf("flush "); }
static bool __thiscall Selectable(U* self) { return self[0x6c0/4]!=0; }
constexpr U ring=0x152a4a0,additional=0x18ed4a0;
struct Original {
    U view[0x600/4]{},camera[0x564/4]{},armies[4][0x160/4]{},owners[4]{};
    U raw[7][0x700/4]{},vtable[17]{},ally=4,enemy=2,flash[3][10]{};
    prim32::Geometry batch;
    Original() {
        std::memcpy(vtable,reinterpret_cast<void*>(0x13a094c),sizeof vtable);
        vtable[16]=P(reinterpret_cast<void*>(Selectable));
        for (U i=0;i<4;++i) {
            owners[i]=P(armies[i]);
            armies[i][0]=i;
        }
        armies[0][0x100/4]=P(&ally);armies[0][0x104/4]=P(&ally)+4;
        armies[0][0x120/4]=P(&enemy);armies[0][0x124/4]=P(&enemy)+4;
        view[0x408/4]=P(owners);
        for (U i=0;i<7;++i) {
            raw[i][0]=P(vtable);
            raw[i][0x1a8/4]=ids[i];
            U army=ids[i]>>20;
            raw[i][0x180/4]=army==255?0:owners[army];
        }
    }
    void Check(const Sample& t) {
        Word(0x18ca63c)=P(view);
        Word(0x18ca58c)=Bits(t.seconds);
        Word(0x18c98b0)=Bits(t.fraction);
        *reinterpret_cast<bool*>(0x1526871)=t.enabled;
        *reinterpret_cast<bool*>(0x18ca5cb)=t.extra;
        Word(0x152689c)=Bits(t.scale);
        view[0x4c0/4]=t.focus ? 0 : ~0u;
        view[0x51c/4]=t.hover<0?0:P(raw[t.hover])+8;
        U sets[]{P(view)+0x4cc,additional,P(view)+0x4e4};
        U masks[]{t.selected,t.additional,t.highlighted};
        for (U i=0;i<7;++i) {
            raw[i][0x698/4]=(t.flags&(1u<<i))?16:0;
            raw[i][0x6c0/4]=(t.selectable>>i)&1;
        }
        for (U k=0;k<3;++k) {
            Call(0x9c5d40,{0,0,0,0,sets[k]});
            for (U i=0;i<7;++i) if (masks[k]&(1u<<i)) {
                U out[3]{};
                Call(0x9c5d70,{0,0,0,0,P(out)},{sets[k],P(raw[i])});
            }
        }
        Word(ring)=Word(ring+4)=ring;
        for (U i=0;i<t.count;++i) {
            auto& p=t.pulses[i];
            auto* f=flash[i];
            f[0]=Word(ring);f[1]=ring;
            Word(f[0]+4)=P(f);Word(ring)=P(f);
            f[2]=p.source<0?0:P(raw[p.source])+8;
            f[4]=p.visible;
            f[5]=Bits(p.elapsed);f[6]=Bits(p.phase);
            f[7]=Bits(p.on);f[8]=Bits(p.off);f[9]=Bits(p.duration);
        }
        for (U j=0;j<3;++j) {
            Call(0xa07f90,{},{P(view),P(camera),P(&batch)});
            for (U f=Word(ring+4);f!=ring;f=Word(f+4)) {
                U entity=Word(f+8);
                State(entity?Word(entity-8+0x1a8):~0u,Word(f+0x10)&255,
                      floats::FromBits(Word(f+0x14)),floats::FromBits(Word(f+0x18)));
            }
            std::printf("| ");
        }
        Word(ring)=Word(ring+4)=ring;
        for (U set:sets) Call(0x9c2560,{set});
    }
};
} // namespace indicators

int main(int argc,char** argv) {
    using namespace indicators;
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x1089d50);
    // Observe high-level rendering calls here. The separate brackets
    // comparison executes the original primitive generation and queue.
    HookJump(0x44e090,reinterpret_cast<void*>(Texture));
    HookJump(0x43a590,reinterpret_cast<void*>(Technique));
    HookJump(0x43a9d0,reinterpret_cast<void*>(Bind));
    HookJump(0xa07000,reinterpret_cast<void*>(Draw));
    HookJump(0x43c680,reinterpret_cast<void*>(Flush));
    Original run;
    int rc=Run(argc,argv,[&](const auto& t){ run.Check(t); });
    Call(0x10bbad0);
    return rc;
}
