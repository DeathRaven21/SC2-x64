#pragma once
#include "usermesh_fixture.h"
#include "../include/gpg/Collision.h"

namespace modelgather {
using namespace usermesh;
template<class Frustum> void Rebuild(Frustum& frustum) {
    if (trial%5) {
        float edge=10.f+((trial*13)%32)*.125f;
        gpg::Plane clip[]={{{-1,0,0},-edge},{{1,0,0},32},{{0,-1,0},32},{{0,1,0},32},
                           {{0,0,-1},32},{{0,0,1},32}};
        frustum.planes.InsertRange(frustum.planes.mStart,clip,clip+6);
    }
    frustum.Rebuild();
}
struct State {
    bool present,animated,drawable,visible;
    int material;
    float axes[3],hp,maximum;

    explicit State(const Sample& s,unsigned phase) {
        present=phase!=2 && phase!=5 && (phase!=7 || (trial&1));
        animated=(phase&1)!=(trial&1);
        drawable=(phase+trial)%7!=2;
        visible=(phase+trial)%5!=3;
        material=int((trial+phase)%7)-1;
        axes[0]=s.scale+.25f*phase;
        axes[1]=axes[0]*.5f;
        axes[2]=axes[0]*1.75f;
        hp=float(int(trial%113)-6)+phase;
        maximum=trial%6 ? 100.f : 0.f;
    }
    static void GenerateCurrent() {
        // Multi-material SCM formats use the supplied empty material list
        // without constructing or submitting a device-dependent shader.
        Generate(5*(trial/3)+2+trial%3);
    }
};
struct Contact {
    U movement,flags,mode;
    bool enable;
    float x;
    Contact(U phase) {
        const U moves[]={0,1,2,8,9,10,0,-1u};
        const U modes[]={4,4,2,4,4,1,4,4,4,4,4,4};
        movement=phase<4 ? 0 : moves[(trial+phase)%8];
        mode=modes[phase];
        flags=phase<3 ? 16 : phase==3 ? 24 : ((trial*43u+phase*13u)&63);
        enable=(phase+trial)%7!=0;
        x=phase*5.f+.25f;
    }
};
inline void ShowFrame(bool visible,bool frozen,const void* transform,const void* offset) {
    std::printf(" %u%u ",unsigned(visible),unsigned(frozen));
    U root[7]{},bone[7]{};
    std::memcpy(root,transform,28);
    std::memcpy(bone,offset,28);
    floats::Print(root[4]);
    floats::Print(bone[4]);
}
inline void UnitSummary(unsigned primary,unsigned secondary,bool shadow,const float* scale) {
    std::printf(" %08x %08x %u ",primary,secondary,unsigned(shadow));
    for (int i=0;i<3;++i) floats::Print(Bits(scale[i]));
}
inline void End(const void* transform,float scale) {
    U bits[7]{};
    std::memcpy(bits,transform,28);
    for (auto word:bits) floats::Print(word);
    floats::Print(Bits(scale));
}
inline void Summary(bool active,bool hidden,bool shadow,int set,const float* axes,float hp,
                    unsigned bones,const float* endpoints) {
    std::printf("%u%u%u %d ",unsigned(active),unsigned(hidden),unsigned(shadow),set);
    for (unsigned i=0;i<3;++i) floats::Print(Bits(axes[i]));
    floats::Print(Bits(hp));
    std::printf("%u ",bones);
    if (active) for (unsigned i=0;i<2;++i) floats::Print(Bits(endpoints[i]));
}
} // namespace modelgather
