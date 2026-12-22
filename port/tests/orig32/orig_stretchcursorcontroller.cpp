#include "script_state.h"
#include "frontend_scene.h"
#include "../stretchcursorcontroller_fixture.h"

namespace stretchcursor {
using frontend32::Byte;
using frontend32::Word;
constexpr U self=0x18f4898;
static ControllerTrial trial{};
static U camera[1]{},point[7]{},builders=0;
static std::string texture;
static U __cdecl Cameras() { return 1; }
static U __stdcall Find(U manager,const char* name) {
    Check(manager==1 && !std::strcmp(name,"WorldCamera"));
    return P(camera);
}
static U __cdecl Interpolate() { return P(point); }
static U __thiscall Project(U owner,U dst,const float* p) {
    Check(owner==P(camera) && p[0]==trial.WX() && p[1]==trial.Top()+2.5f && p[2]==trial.WZ());
    Word(dst)=Bits(p[0]+p[1]);
    Word(dst+4)=Bits(p[2]-p[1]);
    calls+='P';
    return dst;
}
static U __cdecl Context(U* event,U cursor,U mods,U world) {
    Check(cursor==world+0x50c && !mods && world==Word(0x18ca63c));
    std::memset(event,0,96);
    event[0]=trial.Kind(queries);event[1]=trial.Action(queries);
    ++queries;calls+='C';
    return P(event);
}
static U __stdcall Available(U selection) {
    Check(!selection);
    calls+='A';
    return trial.Builder(builders++);
}
static U __stdcall Refresh(U result) {
    calls+='R';
    Call(0x9c5d40,{0,0,0,0,result});
    return result;
}
static void __stdcall SetTexture(const char* path) { texture=path; }

struct OriginalController {
    script32::State vm;
    frontend32::Control items[count],children[count],alpha[12];
    U kids[count]{},owner[16]{},controller[0x840/4]{},world[0x568/4]{};
    U armies[2][0x1a0/4]{},list[2]{P(armies[0]),P(armies[1])},relation[3]{};
    U units[3][0x1b0/4]{},model[0x130/4]{},vt[6]{};
    void Table(U object,const char* name) {
        Call(0x46f8c0,{},{vm.Get(),P(name)});
        Call(0x46f450,{0,object},{P(vm.wrapper),~0u});
        Call(0x426690,{},{vm.Get(),1});
    }
    OriginalController() {
        Check(!vm.Run(commands));
        owner[12]=P(vm.wrapper);
        Word(0x18ca5d0)=P(owner);
        Word(0x18ca63c)=P(world);
        Word(0x18f3b28)=P(controller);
        Word(P(world)+0x408)=P(list);
        Word(P(world)+0x40c)=P(list+2);
        Word(P(world)+0x50c)=1;
        Word(P(world)+0x524)=~0u;
        Byte(0x18ca540)=1;
        armies[1][0]=1;
        for (U j=0;j<3;++j) {
            Word(list[1]+0xe0+32*j)=P(relation+j);
            Word(list[1]+0xe4+32*j)=P(relation+j+1);
            Word(P(units[j])+0x180)=list[0];
            Word(P(units[j])+0x2c)=P(model);
        }
        vt[5]=P(reinterpret_cast<void*>(Project));
        camera[0]=P(vt);
        HookJump(0x9c12a0,reinterpret_cast<void*>(Cameras));
        HookJump(0x9c11a0,reinterpret_cast<void*>(Find));
        HookJump(0xaaba30,reinterpret_cast<void*>(Interpolate));
        HookJump(0xa20090,reinterpret_cast<void*>(Context));
        HookJump(0xbd17d0,reinterpret_cast<void*>(Available));
        HookJump(0xbd1250,reinterpret_cast<void*>(Refresh));
        HookJump(0xb17f00,reinterpret_cast<void*>(SetTexture));
        Table(0x18f3528,"hud");
        Check(Call(0xc04400)==self);
        Table(self+0xbc,"icons");
        for (U i=0;i<count;++i) {
            Word(self+offsets[i])=items[i].Address();
            kids[i]=children[i].Address();
            items[i].data[10]=P(kids+i);
        }
        for (U i=0;i<12;++i)
            Word(self+0x5c+16*(i/3)+4*(i%3))=alpha[i].Address();
        Word(self+0x98)=Bits(2.5f);
        Word(self+0x9c)=Bits(.75f);
        Word(self+0xa0)=Bits(.375f);
        Word(self+0xa4)=Bits(.125f);
    }
    ~OriginalController() {
        Call(0xc04570);
        Call(0x41f710,{0,0x18f3528});
    }
    void Run(ControllerTrial t) {
        trial=t;builders=0;texture="-";
        Check(!vm.Run(t.Modal()?"modal=true":"modal=false"));
        Word(P(world)+0x4c0)=t.Focus();
        Word(P(controller)+0x830)=t.State();
        Check(Call(0xc043d0,{P(controller)})==t.State());
        U out[3]{};
        for (U offset:{P(world)+0x4cc,0x18f3800u}) Call(0x9c5d40,{0,0,0,0,offset});
        for (U j=0;j<3;++j) {
            relation[j]=(t.Relation()>>j)&1;
            if (t.Selected()&(1u<<j)) Call(0x9c5d70,{0,0,0,0,P(out)},{P(world)+0x4cc,P(units[j])});
            if (j<t.Builders()) Call(0x9c5d70,{0,0,0,0,P(out)},{0x18f3800,P(units[j])});
        }
        Word(P(units[0])+0x180)=t.Owner()<2?list[t.Owner()]:0;
        Word(P(units[1])+0x180)=list[0];
        if (t.Reticle()) Call(0xab4ff0,{self+0xd4,P(units[0])});
        if (t.Mouse()) Call(0xab4ff0,{P(world)+0x51c,P(units[1])});
        point[4]=Bits(t.WX());point[5]=Bits(-10);point[6]=Bits(t.WZ());
        Word(P(model)+0x108)=Bits(t.Top());
        Byte(0x18f2542)=t.A();Byte(0x18f2544)=t.X();Byte(0x18f2545)=t.Y();
        Word(self+0x100)=t.Mode();Word(self+0xf0)=t.Prior();
        Word(self+0x50)=Word(self+0x54)=1;
        for (U i=0;i<count;++i) {
            items[i].data[11]=P(kids+i)+(t.Child()?4:0);
            items[i].Flag(0x78)=1;
            children[i].Flag(0x78)=0;
        }
        for (auto& a:alpha) a.data[0x80/4]=Bits(-1);
        auto* r=items[4].data;
        r[2]=11;r[3]=11+t.Width();
        r[4]=13;r[5]=13+t.Height();
        if (t.Frame()) {
            Word(self+0xd0)=0;
            Byte(self+4)=1;
            Call(0xc051d0,{0,self},{Bits(.5f)});
        } else Call(0xc06070,{},{self});
        U visible=0,kid=0;
        for (U i=0;i<count;++i) {
            if (items[i].Flag(0x78)) visible|=1u<<i;
            if (children[i].Flag(0x78)) kid|=1u<<i;
        }
        std::array<U,12> opacity{};
        for (U i=0;i<12;++i) opacity[i]=alpha[i].data[0x80/4];
        Buttons(Word(self+0x50),Call(0xc043c0,{self}),visible,kid,
                r[2],r[4],r[3],r[5],texture.c_str(),opacity);
        Check(!vm.Top() && Word(self+0xf0)==t.Prior());
        Call(0xab4ff0,{self+0xd4,0});
        Call(0xab4ff0,{P(world)+0x51c,0});
        for (U offset:{P(world)+0x4cc,0x18f3800u}) Call(0x9c2560,{offset});
        for (auto& unit:units) Check(!unit[2]);
    }
};
} // namespace stretchcursor

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    frontend32::Prepare();
    stats32::PrepareValues(true);
    HookJump(0xefecbe,reinterpret_cast<void*>(std::sprintf));
    Call(0xb5d550);
    for (auto a:{0x10699c0,0x10699e0,0x106b940,0x106b960,0x1069960,0x1069980,
                 0x106b8e0,0x106b900,0x1069a20,0x1069a40,0x1069a80,0x1069aa0,0x1069ac0,0x1069ae0})
        Call(a);
    Call(0xb661b0);
    return stretchcursor::Controllers<stretchcursor::OriginalController>(argc,argv);
}
