#include "frontend_scene.h"
#include "blueprint.h"
#include "../skirmishmenu_fixture.h"

namespace skirmishmenu {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f7000;
static frontend32::Scene* scene;
static U wrapper,prefs,vt[8];
static U __cdecl Lua() { return wrapper; }
static U __cdecl ReadAI(const char* path,U* env) {
    Check(!std::strcmp(path,"/lua/ui/lobby/aitypes.lua"));
    U table[5]{};
    blueprint32::Get(wrapper,table,"lobby");
    Call(0x426620,{0,P(env)},{P(table)});
    Call(0x422870,{0,P(table)});
    return 1;
}
static U __stdcall LoadScene(const char* alias,const char* name) {
    mainmenu::Load(alias,name);
    return scene->Address();
}
static void __cdecl Hidden(U ptr) {
    Check(ptr==scene->Address() && !scene->Visible() && scene->Active());
    mainmenu::Transition(false);
}
static U __cdecl Prefs() { return trial.Preferences()?P(&prefs):0; }
static int __fastcall GetInt(U owner,U,Text* key,int fallback) {
    Check(owner==P(&prefs));
    return Integer(key->c_str(),fallback);
}
static U __fastcall GetText(U owner,U,Text* output,Text* key,Text* fallback) {
    Check(owner==P(&prefs));
    stats32::Init(*output,Preference(key->c_str(),fallback->c_str()).c_str());
    return P(output);
}
static void __stdcall Drop(U task) { Check(task!=0); }
static void Walk(U node,U end,bool levels) {
    if (node==end) return;
    Walk(Word(node),end,levels);
    if (levels) Level(int(Word(node+12)),Word(node+16));
    else Slot(int(Word(node+12)),Byte(node+16));
    Walk(Word(node+8),end,levels);
}
static void DumpString(U address) {
    const auto* s=reinterpret_cast<const Text*>(address);
    ItemText(std::string(s->c_str(),s->size));
}

struct Original {
    script32::State vm;
    frontend32::Scene panel;
    frontend32::Control controls[Count];
    Original() {
        wrapper=P(vm.wrapper);
        scene=&panel;
        frontend32::Prepare();
        frontend32::localize=Lookup;
        frontend32::refresh=[](U p) {
            Check(!Word(p+0x98));
            Refresh(reinterpret_cast<Text*>(p+0x58)->c_str());
        };
        Word(0x18ca66c)=P(reinterpret_cast<void*>(Hidden));
        prefs=P(vt);
        vt[4]=P(reinterpret_cast<void*>(GetInt));
        vt[7]=P(reinterpret_cast<void*>(GetText));
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        HookJump(0x503090,reinterpret_cast<void*>(ReadAI));
        HookJump(0xb26ad0,reinterpret_cast<void*>(LoadScene));
        HookJump(0xaca9b0,reinterpret_cast<void*>(Prefs));
        HookJump(0x475260,reinterpret_cast<void*>(Movie));
        HookJump(0x414d50,reinterpret_cast<void*>(Drop));
        for (int i=0;i<Count;++i) controls[i].Init(Name(i).c_str());
        Check(!vm.Run(script));
    }
    ~Original() { Word(0x18ca66c)=0; }
    void Start() {
        Check(Call(0xc6d930)==self && !Word(self) && !Word(self+0x54) && !Word(self+0x58));
        Check(!Byte(self+0x98) && !Byte(self+0x99) && !Byte(self+0x9a));
        Check(!vm.Run(("build("+std::to_string(trial.i)+")").c_str()));
        Byte(0x18ca540)=trial.Controller();
        panel.Reset(trial.Visible(),trial.Active());
        for (int i=0;i<Count;++i) {
            auto& item=controls[i];
            item.Flag(0x78)=1;
            item.data[0x98/4]=i>=8 && i<12 && trial.Pressed(i);
            if (trial.Has(i)) panel.Add(item);
        }
        Call(0xc6dcc0);
        Check(Byte(self+0x99) && Word(self)==panel.Address());
        Word(self-4)=Call(0xefe00e,{},{8});
        if (trial.i&8) Check((Call(0xc6dc70)&255)==1 && !Word(self-4));
    }
    void Levels() {
        for (U j=0;j<trial.i%11;++j) {
            int id=int(j)-6;
            U value=Call(0xc0b1f0,{self+0x8c,0,0,0,0,P(&id)});
            *reinterpret_cast<float*>(value)=float(j)*.5f;
        }
        U first[3]{},second[3]{};
        Check(Call(0xc6d810,{},{P(first)})==P(first));
        Check(Call(0xc6d8b0,{},{P(second),P(first)})==P(second));
        Call(0xc079f0,{},{P(first)});
        Walk(Word(second[1]+4),second[1],true);
        Call(0xc079f0,{},{P(second)});
    }
    void Load() {
        Byte(self+0x9a)=1;
        Word(self+0xc0)=97;
        int extra=99;
        Byte(Call(0xc81b60,{self+0x80,P(&extra)}))=1;
        Call(0x405770,{0,self+0x9c},{P("test name to be cleared"),23});
        Call(0xc6dd80,{},{self});
        Check(Byte(self+0x98) && !Byte(self+0x9a) && !Word(self+0xb0) && !vm.Top());
        Check(Word(self+0x4c)==3);
    }
    void Dump() {
        for (U option=Word(self+0x28);option!=Word(self+0x2c);option+=0xa8) {
            Check(Word(option+0xa0)==Word(option+0xa4));
            Option(int(Word(option)),int(Word(option+4)),int(Word(option+8)));
            for (U j=0;j<5;++j) DumpString(option+0xc+28*j);
            for (U p=Word(option+0x9c);p!=Word(option+0xa0);p+=0x54)
                for (U j=0;j<3;++j) DumpString(p+28*j);
        }
        auto& list=controls[Dropdown];
        for (U text=list.data[49];text!=list.data[50];text+=28) DumpString(text);
        U end=Word(self+0x84);
        Walk(Word(end+4),end,false);
        U hidden=0,pressed=0;
        for (int j=0;j<Count;++j) {
            if (!controls[j].Flag(0x78)) hidden|=1u<<j;
            if (controls[j].data[0x98/4]) pressed|=1u<<j;
        }
        Status(panel.Visible(),hidden,pressed,Word(self+0x40)==controls[Context].Address(),Word(self+0xc0));
    }
    void Stop() {
        Call(0xc6f1e0);
        Check(!Word(self-4) && !Byte(self+0x98) && !Byte(self+0x99) && Word(self+0x28)==Word(self+0x2c));
        Call(0x40f410,{0,0,0,0,controls[Dropdown].Address()+0xc0});
        Call(0xc6db60);
        Check(!vm.Top() && !Word(self+0x84) && !Word(self+0x48));
    }
};
} // namespace skirmishmenu
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    stats32::PrepareValues(true);
    return skirmishmenu::Run<skirmishmenu::Original>(argc,argv);
}
