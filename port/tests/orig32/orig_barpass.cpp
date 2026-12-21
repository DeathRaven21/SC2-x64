#include "bar_font.h"
#include "prim_batch.h"
#include "../barpass_fixture.h"
#include <cstring>

namespace barpass {
using floats::Bits;
using bvser32::Word;
static bool attached;
static bool __cdecl Profile(const char* name) {
    if (std::strcmp(name,"show_attached_unit_lifebars")) std::abort();
    return attached;
}
static void __stdcall Technique(U,const char* name) { std::printf("%s ",name); }
static void __stdcall Bind(U) { std::printf("w "); }
static void __stdcall Flush(U) { std::printf("f "); }
static U __thiscall Camera(U* self) { return self[1]; }
static U __thiscall Visible(U* self) { return P(self+2); }
static U __thiscall Focus(U* self,U out) {
    std::memcpy(reinterpret_cast<void*>(out),self+4,12);
    return out;
}

struct Original {
    U viewer[0x580/4]{},camera[0x564/4]{},vtable[48]{},world[7]{};
    U state[0xac/4]{},entries[Count*13]{},visible[Count*2+2]{},head[11]{},node[11]{};
    U raw[Count][0x720/4]{},bp[Count][0x500/4]{},army[3][0x120/4]{};
    prim32::Geometry batch;
    Original() {
        batch.Reserve();
        vtable[2]=P(reinterpret_cast<void*>(Camera));
        vtable[0xb0/4]=P(reinterpret_cast<void*>(Visible));
        vtable[0xbc/4]=P(reinterpret_cast<void*>(Focus));
        world[0]=P(vtable);
        world[1]=P(camera);
        world[2]=P(visible);
        world[3]=P(visible+Count*2+2);
        for (unsigned i=0;i<4;++i) camera[0x1c/4+5*i]=camera[0x5c/4+5*i]=Bits(1.f);
        camera[0x550/4]=Bits(.03125f);
        state[0x8c/4]=state[0x90/4]=P(entries);
        state[0x94/4]=P(entries)+sizeof entries;
        Word(0x18efefc)=P(state);
        Word(0x18cebbc)=0x7fc00000;
        barlabels::String(0x152aa60,"Arial");
        head[0]=P(node);
        reinterpret_cast<unsigned char*>(head)[0x29]=1;
        node[0]=node[1]=node[2]=P(head);
        barlabels::String(P(node)+12,"5");
    }
    ~Original() {
        Word(0x18efefc)=0;
        batch.Cleanup();
    }
    void Check(const Sample& s) {
        Word(0x18eff78)=0;
        *reinterpret_cast<bool*>(0x15266d3)=s.tick%7!=2;
        *reinterpret_cast<bool*>(0x15266dc)=s.tick%11!=4;
        attached=s.showAttached;
        *reinterpret_cast<bool*>(0x152667b)=s.enabled;
        *reinterpret_cast<bool*>(0x15266d0)=s.nis;
        *reinterpret_cast<bool*>(0x18ca5d6)=s.force;
        Word(0x15266c8)=Bits(s.cutoff);
        viewer[0x4c4/4]=U(s.viewer);
        viewer[0x474/4]=s.tick;
        viewer[0x51c/4]=P(raw[s.hover])+8;
        std::memcpy(camera+0x534/4,&s.scaled,16);
        camera[0x55c/4]=Bits(s.width);
        camera[0x560/4]=Bits(s.height);
        std::memcpy(world+4,&s.focus,12);
        for (unsigned j=0;j<3;++j) {
            army[j][0x100/4]=P(&s.ally[j]);
            army[j][0x104/4]=P(&s.ally[j])+4;
        }
        for (unsigned j=0;j<Count;++j) {
            const auto& u=s.units[j];
            auto* r=raw[j];
            visible[2*j]=P(r)+8;
            r[0]=0x13a094c;
            r[0x1c0/4]=0x13a09e4;
            r[0x180/4]=P(army[j%3]);
            r[0x1a8/4]=u.id;
            r[0x1ac/4]=P(bp[j]);
            barlabels::String(P(r)+0x2a0,j%3==1?"Hero":"");
            barlabels::String(P(r)+0x2bc,j%4==0?"Unit":"");
            r[0x690/4]=P(head);
            r[0x694/4]=j%5==0;
            r[0x698/4]=u.flags;
            r[0x64/4]=Bits(u.health);
            r[0x68/4]=Bits(100.f);
            r[0x254/4]=Bits(-1.f);
            r[0x24c/4]=u.state?1u<<(u.state-32):0;
            r[0x70/4]=r[0x8c/4]=Bits(1.f);
            r[0xa8/4]=Bits(1.f);
            r[0x1a0/4]=Bits(-1.f);
            std::memcpy(r+0x80/4,&u.position,12);
            std::memcpy(r+0x9c/4,&u.previous,12);
            reinterpret_cast<unsigned char*>(r)[0x15d]=u.dead;
            reinterpret_cast<unsigned char*>(r)[0x292]=u.attached;
            bp[j][0xfc/4]=u.render;
            reinterpret_cast<unsigned char*>(bp[j])[0x47d]=u.hidden;
        }
        batch.vertices.end=batch.vertices.start;
        batch.indices.end=batch.indices.start;
        batch.topology=0;
        Call(0xa5fbe0,{},{P(viewer),P(world),P(&batch),Bits(s.fraction),s.suppressText});
        Print(batch.view);Print(batch.projection);
        lifebars::Result(0,0,batch.topology,batch.vertices.start,batch.vertices.size(),
                        batch.indices.start,batch.indices.size());
    }
};
} // namespace barpass

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    barlabels::Install();
    Call(0x10671e0);
    Call(0x10647a0);
    HookJump(0xac7200,reinterpret_cast<void*>(barpass::Profile));
    HookJump(0x43a590,reinterpret_cast<void*>(barpass::Technique));
    HookJump(0x43a9d0,reinterpret_cast<void*>(barpass::Bind));
    HookJump(0x43c680,reinterpret_cast<void*>(barpass::Flush));
    barpass::Original original;
    return barpass::Run(argc,argv,[&](const auto& s){original.Check(s);});
}
