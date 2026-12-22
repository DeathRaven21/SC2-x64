#include "frontend_scene.h"
#include "blueprint.h"
#include "../optionscontroller_fixture.h"

namespace optionscontroller {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f6d10;
static U wrapper,prefs[29],methods[21],confirm;
static frontend32::Control* items;
static int Id(U p) {
    for (int j=0;j<rows;++j) if (p==items[j].Address()) return j;
    Check(false);
    return -1;
}
static void __fastcall Cue(U owner,U,const Text* name) { Check(owner==0x18f0c20);Sound(name->c_str()); }
static U __fastcall Input(U p,U,U* event) {
    Check(event[0]==22 && event[2]==floats::Bits(-1.f) && event[3]==event[2]);
    return Press(Id(p));
}
static U __fastcall Read(U owner,U,U* out,const Text* key) {
    Check(owner==P(prefs) && !std::strcmp(key->c_str(),"profile"));
    std::memset(out,0,20);
    blueprint32::Get(wrapper,out,"absent");
    return P(out);
}
static void __stdcall Reload(U p) { Check(p==self);Load(); }
static void __stdcall Dialog(const char* text,const char* yes,U fn,const char* no,U b,U c,U d,U e,U f,U pause) {
    Check(!b && !c && !d && !e && !f && pause);
    Check(fn==0xc65ec0 || fn==0xc624f0);
    Ask(text,yes,no);
    confirm=fn;
}
static void __cdecl Show(U p) { Check(p==Word(self));Return(true); }
static void __cdecl Hide(U p) { Check(p==Word(self+4));Return(false); }
struct Original {
    script32::State vm;
    frontend32::Scene top,page;
    frontend32::Control parent,controls[2*rows],front,game;
    U children[rows],defs[rows][24]{},records[rows][52]{};
    Original() {
        frontend32::Prepare();
        stats32::PrepareValues(true);
        frontend32::localize=Lookup;
        frontend32::refresh=[](U p) { Highlight(Id(p),int(Word(p+0x98))); };
        items=controls;
        wrapper=P(vm.wrapper);
        methods[7]=P(reinterpret_cast<void*>(Cue));
        methods[16]=P(reinterpret_cast<void*>(Read));
        methods[20]=0xac9040;
        prefs[0]=Word(0x18f0c20)=P(methods);
        Word(0x18f1c90)=P(prefs);
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hide));
        Word(0x18ca770)=P(reinterpret_cast<void*>(Show));
        Word(0x18ca63c)=Word(0x18f207c)=0;
        Byte(0x18ca540)=1;
        HookJump(0xacaa50,reinterpret_cast<void*>(Save));
        HookJump(0xc5ef90,reinterpret_cast<void*>(Reload));
        HookJump(0xc88080,reinterpret_cast<void*>(Dialog));
        HookJump(0xb11c10,reinterpret_cast<void*>(Input));
        Check(Call(0xc5e2a0)==self);
        Word(self)=top.Address();
        front.Init("g_frontend");
        game.Init("g_ingame");
        Word(self+0x20)=P(records);
        Word(self+0x24)=Word(self+0x28)=P(records+rows);
        parent.data[10]=P(children);
        parent.data[11]=parent.data[12]=P(children+rows);
        page.Reset(true,true);
        for (int j=0;j<2*rows;++j) {
            auto& w=controls[j];
            w.Init(Name(j).c_str());
            page.Add(w);
            if (j>=rows) { w.data[20]=j-rows;continue; }
            children[j]=w.Address();
            w.data[16]=parent.Address();
            defs[j][23]=j;
            w.data[18]=P(defs[j]);
            w.data[2]=10;w.data[3]=110;w.data[4]=20*j;w.data[5]=20*j+18;
            U p=P(records[j]);
            Call(0xc5e1a0,{},{p});
            stats32::Init(*reinterpret_cast<Text*>(p+0x24),groups[j]);
            Word(p+0x20)=1;
            Word(p+0x40)=j%3;
            blueprint32::Get(wrapper,records[j]+35,"absent");
            for (int n=0;n<3;++n) {
                U choice[16]{};
                stats32::Init(*reinterpret_cast<Text*>(choice),"");
                stats32::Init(*reinterpret_cast<Text*>(choice+7),"");
                Call(0xc661c0,{0,P(choice),0,0,0,p+0xbc});
                Call(0xc61530,{},{P(choice)});
            }
        }
    }
    ~Original() {
        for (auto& v:records) Call(0xc61390,{},{P(v)});
        Word(self+0x20)=Word(self+0x24)=Word(self+0x28)=0;
        Call(0xc5e350);
        Word(0x18ca66c)=Word(0x18ca770)=Word(0x18f0c20)=Word(0x18f1c90)=0;
    }
    void Start() {
        confirm=0;
        prefs[0x34/4]=trial.File();
        Byte(P(prefs)+0x71)=trial.Corrupt();
        top.Reset(false,true);
        top.Add(front);
        top.Add(game);
        page.Visible()=Byte(0x18f253c)=1;
        Word(self+4)=page.Address();
        Word(self+0x30)=controls[trial.Selected()].Address();
        for (int j=0;j<rows;++j) {
            controls[j].data[21]=trial.Button(j)?7:6;
            controls[j].Flag(0x78)=trial.Visible(j);
            controls[j].data[0x98/4]=j==trial.Selected();
            Byte(P(records[j]))=Byte(P(records[j])+0xcc)=0;
            records[j][18]=trial.Index(j);
        }
    }
    bool Analog(Motion m,int type,int axis) {
        U event[15]{U(type)};
        event[10]=axis;
        event[11]=(U(m.x)&65535)|(U(m.y)<<16);
        event[12]=(U(m.dx)&65535)|(U(m.dy)<<16);
        return frontend32::Dispatch(0xc65510,parent,event,"");
    }
    bool Button() {
        U event[15]{U(trial.Type())};
        event[14]=trial.Key();
        return frontend32::Dispatch(0xc65040,parent,event,trial.Argument());
    }
    void Dump() {
        Check(!vm.Top());
        State(Id(Word(self+0x30)),page.Visible(),top.Visible(),Byte(0x18f253c));
        for (auto& v:records) std::printf(" %d%d",int(v[18]),int(Byte(P(v))));
    }
    void Confirm() { if (confirm) Call(confirm); }
};
} // namespace optionscontroller
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return optionscontroller::Run<optionscontroller::Original>(argc,argv);
}
