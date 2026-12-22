#pragma once
#include "bvser.h"
#include "frustum.h"
#include "prim_batch.h"
#include "spatialtree.h"
#include "../projectileview_fixture.h"

namespace projectileview {
using bvser32::Word;
inline void Flag(U p,bool on) { *reinterpret_cast<unsigned char*>(p)=on; }
inline bool Flag(U p) { return *reinterpret_cast<unsigned char*>(p)!=0; }
inline U sheet[8]{},color;
inline void __stdcall Technique(U,const char* name) { std::printf("%s ",name); }
inline U __cdecl File(U out,const char* name,U border) {
    Check(border==0);
    Word(out)=Lookup(name)?P(sheet):0;
    Word(out+4)=0;
    return out;
}
inline U __cdecl Solid(U out,U argb) {
    color=argb;
    Word(out)=P(&color);
    Word(out+4)=0;
    return out;
}
inline void __stdcall Bind(U* texture) {
    Print(*texture==P(&color)?color:~0u);
}
inline void __stdcall Flush(prim32::Geometry* batch) {
    if (batch->vertices.size()) batch->Trace();
    batch->Clear();
}
inline void Prepare() {
    bvser32::Redirect();
    HookJump(0x43a590,reinterpret_cast<void*>(Technique));
    HookJump(0x44e090,reinterpret_cast<void*>(File));
    HookJump(0x44d3d0,reinterpret_cast<void*>(Solid));
    HookJump(0x43a9d0,reinterpret_cast<void*>(Bind));
    HookJump(0x43c680,reinterpret_cast<void*>(Flush));
    Call(0x10671c0);
}

struct Scene {
    U session[0x500/4]{},*db=session+0x68/4;
    U raw[Max][0x300/4]{},bp[Max][0x240/4]{},mesh[Max][0x80/4]{};
    U slots[Max][2]{};
    std::string names[Max];
    struct {
        U data[0x360/4]{};
        planes32::Frustum world;
        U other[0x80/4]{};
    } camera;
    prim32::Geometry batch;
    Scene() {
        batch.Reserve();
        Check(Call(0x532a30,{},{P(db)})==P(db));
        Call(0x532bf0,{0,256,0,0,P(db)},{256});
        for (U p=db[1];p!=db[2];p+=4)
            if (Word(p)) tree::Original::InitMasks(tree::Ptr(Word(p)));
    }
    ~Scene() {
        for (auto& slot:slots) Call(0x5328a0,{P(slot)});
        Call(0x532ae0,{},{P(db)});
        batch.Cleanup();
    }
    void Apply(const View& v) {
        U addr=P(&camera);
        std::memcpy(reinterpret_cast<void*>(addr+0x9c),&v.vp,sizeof v.vp);
        std::memcpy(reinterpret_cast<void*>(addr+0x534),&v.scaled,sizeof v.scaled);
        Word(addr+0x55c)=Bits(v.width);
        Word(addr+0x560)=Bits(v.height);
        for (U j=0;j<v.count;++j) {
            const auto& e=v.objects[j];
            auto* r=raw[j];
            if (!slots[j][0])
                Call(0x532710,{P(slots[j])},{P(db),P(r),0x400u|((e.id>>20)&255)});
            r[0]=0x139f18c;
            r[0xc/4]=P(session);
            r[0x1a8/4]=e.id;
            r[0x1ac/4]=P(bp[j]);
            r[0x70/4]=r[0x8c/4]=r[0xa8/4]=Bits(1.f);
            r[0x1a0/4]=Bits(-1.f);
            std::memcpy(r+0x80/4,&e.position,12);
            std::memcpy(r+0x9c/4,&e.previous,12);
            Flag(P(r)+0x15d,e.dead);
            r[0x50/4]=e.mesh?P(mesh[j]):0;
            mesh[j][0x70/4]=Bits(e.fade);
            auto& name=names[j];
            name=Path(j,e.icon);
            bp[j][0x16c/4]=U(name.size());
            bp[j][0x170/4]=name.size()<16?15:U(name.size());
            if (name.size()<16) std::memcpy(bp[j]+0x15c/4,name.c_str(),name.size()+1);
            else bp[j][0x15c/4]=P(name.c_str());
            gpg::AxisAlignedBox box{e.position,e.position};
            Call(0x5328b0,{},{P(slots[j]),P(&box)});
        }
    }
};
} // namespace projectileview
