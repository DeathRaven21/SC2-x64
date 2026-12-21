#include "bvser.h"
#include "prim_batch.h"
#include "../iconpass_fixture.h"
#include <cstring>

namespace iconpass {
using bvser32::Word;
using floats::Bits;
static bool attached;
static bool __cdecl Profile(const char* name) {
    if (std::strcmp(name,"show_attached_unit_lifebars")) std::abort();
    return attached;
}
static void __stdcall Technique(U,const char* name) { std::printf("%s ",name); }
static void __stdcall Flush(U) { std::printf("f "); }
static U __thiscall Camera(U* self) { return self[1]; }
static U __thiscall Visible(U* self) { return P(self+2); }
static U __thiscall Focus(U* self,U out) {
    std::memcpy(reinterpret_cast<void*>(out),self+4,12);
    return out;
}
static float __thiscall Distance(float* self) { return self[7]; }
static float __thiscall Maximum(float* self,U a,U b) {
    if (a || b) std::abort();
    return self[8];
}
static U __thiscall Category(U* self,const char* name) {
    if (std::strcmp(name,"CARRIER")) std::abort();
    return self[1];
}
static bool __thiscall Mobile(U* bp) { return bp[1]!=0; }
static void __cdecl Emit(U* record,U) {
    Print(Word(record[0]+0x1a8));
    for (int j:{2,3,4,5,7,9,11}) Print(record[j]);
    Print(record[12]&255u);
}
static void Flag(U address,bool value) { *reinterpret_cast<bool*>(address)=value; }
struct Original {
    U viewer[0x580/4]{},camera[0x564/4]{},vtable[55]{},world[9]{};
    U state[0xac/4]{},visible[Count*2+2]{},generic[16]{};
    U raw[Count][0x720/4]{},bp[Count][0x500/4]{},mesh[Count][32]{},bpvt[5]{};
    U army[3][0x180/4]{},owners[3]{},rect[6]{},map[2]{},entry[14]{};
    U root[6]{},carrier[6]{},rules[2]{},bits[6]{},mask=1;
    prim32::Geometry batch;
    Original() {
        batch.Reserve();
        vtable[2]=P(reinterpret_cast<void*>(Camera));
        vtable[0xb0/4]=P(reinterpret_cast<void*>(Visible));
        vtable[0xbc/4]=P(reinterpret_cast<void*>(Focus));
        vtable[0x50/4]=P(reinterpret_cast<void*>(Distance));
        vtable[0x54/4]=P(reinterpret_cast<void*>(Maximum));
        vtable[0xc8/4]=P(reinterpret_cast<void*>(Category));
        bpvt[4]=P(reinterpret_cast<void*>(Mobile));
        world[0]=P(vtable);
        world[1]=P(camera);
        world[2]=P(visible);
        world[3]=P(visible+Count*2+2);
        for (unsigned i=0;i<8;++i) generic[2*i]=i+1;
        state[0x20/4]=16;
        state[0x2c/4]=P(generic);
        state[0x38/4]=14;
        state[0x40/4]=15;
        Word(0x18efefc)=P(state);
        Word(0x18cebbc)=0x7fc00000;
        viewer[0]=P(vtable);
        viewer[0x408/4]=P(owners);
        for (unsigned j=0;j<3;++j) {
            owners[j]=P(army[j]);
            army[j][0]=j;
        }
        viewer[0x34/4]=P(entry);entry[0x34/4]=P(map);map[1]=P(rect);
        std::memcpy(rect+2,area,16);
        viewer[0x60/4]=P(root);
        root[1]=P(carrier);root[5]=0x101;
        carrier[0]=carrier[1]=carrier[2]=P(root);
        carrier[3]=1;carrier[4]=P(raw[0]);
        viewer[0x30/4]=P(rules);rules[0]=P(vtable);rules[1]=P(bits);
        bits[4]=P(&mask);bits[5]=P(&mask)+4;
    }
    ~Original() {
        Word(0x18efefc)=0;
        state[0x2c/4]=0;
        Call(0xa63760,{},{P(state)});
        batch.Cleanup();
    }
    void Check(const Sample& s) {
        attached=s.showAttached;
        Flag(0x15266d1,s.enabled);
        Flag(0x15266d2,s.nis);
        Flag(0x18ca5d7,s.always);
        Flag(0x15266de,s.zoomTest);
        Word(0x152671c)=Bits(s.zoomCutoff);
        world[7]=Bits(s.zoom);world[8]=Bits(s.maximum);
        viewer[0x4c0/4]=U(s.focusArmy);
        viewer[0x4c4/4]=U(s.viewer);
        viewer[0x474/4]=U(s.tick);
        viewer[0x51c/4]=s.hover<int(Count)?P(raw[s.hover])+8:0;
        std::memcpy(camera+0x534/4,&s.scaled,16);
        camera[0x55c/4]=Bits(s.width);
        camera[0x560/4]=Bits(s.height);
        std::memcpy(world+4,&s.focus,12);
        for (unsigned j=0;j<3;++j) {
            army[j][0x100/4]=P(&s.allies[j]);
            army[j][0x104/4]=P(&s.allies[j])+4;
        }
        const U selected=P(viewer)+0x4cc;
        Call(0x9c5d40,{0,0,0,0,selected});
        for (unsigned j=0;j<Count;++j) {
            const auto& e=s.entities[j];
            auto* r=raw[j];
            visible[2*j]=P(r)+8;
            r[0]=e.unit?0x13a094c:0x139f18c;
            r[0xc/4]=P(viewer);
            r[0x1c0/4]=0x13a09e4;
            r[0x180/4]=owners[j%3];
            r[0x1a8/4]=e.id;
            r[0x1ac/4]=P(bp[j]);
            r[0x698/4]=e.flags;
            r[0x234/4]=e.stunned;
            r[0x244/4]=e.disabled;
            r[(0x5c0+0xac)/4]=e.toggles;
            r[0x70/4]=r[0x8c/4]=Bits(1.f);
            r[0xa8/4]=Bits(1.f);
            r[0x1a0/4]=Bits(-1.f);
            std::memcpy(r+0x80/4,&e.position,12);
            std::memcpy(r+0x9c/4,&e.previous,12);
            Flag(P(r)+0x15d,e.dead);Flag(P(r)+0x15c,e.building);
            Flag(P(r)+0x292,e.attached);Flag(P(r)+0x293,e.paused);
            r[0xb0/4]=e.carrier?1:0xf0000000u;
            r[0x124/4]=e.fly?16:1;
            r[0x128/4]=e.custom?13:0;
            r[0x50/4]=e.mesh?P(mesh[j]):0;
            mesh[j][0x70/4]=Bits(e.limit);mesh[j][0x7c/4]=e.draw;
            bp[j][0]=P(bpvt);bp[j][1]=e.mobile;
            bp[j][0x16c/4]=e.hasIcon;
            bp[j][0x174/4]=e.priority;
            for (U k=0;k<4;++k) bp[j][0x178/4+2*k]=(j==15 && s.tick%5==0)?0:k+9;
            Flag(P(bp[j])+0x2d6,e.fly);
            if (e.selected) {
                U out[3]{};
                Call(0x9c5d70,{0,0,0,0,P(out)},{selected,P(r)});
            }
        }
        Call(0xa5ed90,{},{P(viewer),P(world),P(&batch),Bits(s.fraction)});
        Print(batch.view);Print(batch.projection);
        Call(0x9c2560,{selected});
    }
};
} // namespace iconpass

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0xac7200,reinterpret_cast<void*>(iconpass::Profile));
    HookJump(0x43a590,reinterpret_cast<void*>(iconpass::Technique));
    HookJump(0xa60ee0,reinterpret_cast<void*>(iconpass::Emit));
    HookJump(0x43c680,reinterpret_cast<void*>(iconpass::Flush));
    iconpass::Original original;
    return iconpass::Run(argc,argv,[&](const auto& s){original.Check(s);});
}
