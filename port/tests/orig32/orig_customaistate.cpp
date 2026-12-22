#include "custom_ai_owners.h"
#include "campaign_menu.h"
#include "../customaistate_fixture.h"

namespace customaistate {
using campaignmenu::Byte;
constexpr U self=0x18f5af8;
static U screen=0;
static U __stdcall LoadScene(const char* alias,const char* name) {
    Load(alias,name);
    return screen;
}
static void __cdecl Hidden(U scene) {
    Check(scene==screen && !Byte(scene+0x24) && Byte(scene+0x25));
    std::printf(" hide");
}
struct Original {
    Case trial;
    campaignmenu::Panel panel;
    U controls[10][44]{},children[2]{};
    static void Setup() {
        bvser32::Redirect();
        Field(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
        HookJump(0xb27830,reinterpret_cast<void*>(campaignmenu::Resolve));
        HookJump(0xb26ad0,reinterpret_cast<void*>(LoadScene));
        // Initializers for neighboring packed words and unused float sentinels.
        for (U address:{0x1092d10,0x1092d30,0x1092d50,0x1092d70,0x1092d90,
                        0x1092da0,0x1092db0,0x1092dc0,0x1092e40,0x1092e60,0x1092e80})
            Call(address);
        for (U p:{0x18f5a28,0x18f5ae4}) {
            Check(Field(p)==Field(0x1518c30) && Field(p-4)==0x80000000);
        }
        Check(Field(0x18f5a00)==Field(0x1518c40) && Field(0x18f5ad0)==Field(0x1518c40));
        Check(!Field(0x18f5aec));
        for (U p:{0x18f5af4,0x152b9a4,0x152b9ac,0x152b9b4}) Check(!(Field(p)&0xffffff));
        Call(0x1092e30);
        Check(!Field(0x18f5c80));
        Call(0x10c0770);
    }
    explicit Original(Case t) : trial(t) {
        std::memset(reinterpret_cast<void*>(self),0,0x98);
        if (t.i%2) Check(Call(0xc326a0)==self);
        else Call(0x1092dd0);
        screen=P(panel.scene);
        Byte(screen+0x24)=t.Visible();
        Byte(screen+0x25)=t.Active();
        for (U j=0;j<10;++j) if (t.Have(j)) {
            stats32::Init(*reinterpret_cast<S*>(controls[j]+22),names[j]);
            panel.Add(controls[j]);
            controls[j][30]=1;
        }
        controls[0][2]=t.X();controls[0][4]=t.Y();
        controls[1][19]=-777;
        controls[3][30]=(t.i&4)!=0;
        if (t.Have(8)) Link(0,3,8);
        if (t.Have(8) && t.Have(9)) Link(1,8,9);
    }
    ~Original() {
        Call(trial.i%2?0xc32480:0x10c06e0);
        for (U offset:{4,8,12,0x2c,0x30,0x34,0x3c,0x40,0x80,0x84,0x90,0x94}) Check(!Field(self+offset));
        for (U j=0;j<10;++j) if (trial.Have(j)) stats32::Take(*reinterpret_cast<S*>(controls[j]+22));
    }
    void Link(U i,U p,U c) {
        children[i]=P(controls[c]);
        controls[p][10]=P(children+i);controls[p][11]=controls[p][10]+4;
    }
    void Trace() {
        State(Byte(self+0x20),Byte(self+0x21),int(Field(self+0x24)),int(Field(self+0x44)),
              int(Field(self+0x48)),int(Field(self+0x4c)),int(Field(self+0x50)));
        for (U offset:{4,8,12,0x2c,0x30,0x34,0x40,0x64,0x84,0x94}) Check(!Field(self+offset));
        for (U offset:{0x3c,0x80,0x90}) Check(Field(self+offset) && Field(Field(self+offset))==Field(self+offset));
    }
    void Initialize() {
        Field(self+0x64)=1;
        Byte(self+0x21)=1;
        Call(0xc32e90,{0,self});
    }
    void Dump() {
        Check(Field(self+0x10)==screen);
        U mask=0;
        for (U j=0;j<8;++j) {
            U p=Field(self+0x54+4*j+(j>=4?8:0));
            Check(p==(trial.Have(j)?P(controls[j]):0));
            if (p) mask|=1u<<j;
        }
        Controls(Byte(screen+0x24),Byte(screen+0x25),int(controls[1][19]),controls[3][30],
                 controls[8][30],controls[9][30],mask);
    }
    void Populate() {
        if (!(trial.i%3)) return;
        sti32::strings::Insert(*reinterpret_cast<sti32::strings::RawMap*>(self+0x8c),
                               {"difficulty",Item(trial.i)},true);
        U id=1,element=P(controls[1]);
        Field(Call(0xc3c0e0,{self+0x38,P(&element)}))=id;
        S name{};
        stats32::Init(name,names[2]);
        Field(Call(0xc3c290,{0,P(&name)},{self+0x7c}))=id;
        stats32::Take(name);
        Call(0xc3bf10,{0,0,self+0x28,0,0,P(&id)});
        U row[12]{};
        Call(0xc32420,{},{P(row)});
        Set(P(row),names[2]);
        Call(0xc3bf10,{0,0,P(row+7),0,0,P(&id)});
        Call(0xc3bfe0,{self,P(row)});
        Call(0xc37530,{},{P(row)});
    }
};
} // namespace customaistate

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return customaistate::Run<customaistate::Original>(argc,argv);
}