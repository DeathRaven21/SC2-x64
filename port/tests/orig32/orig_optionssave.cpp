#include "frontend_scene.h"
#include "blueprint.h"
#include "../optionssave_fixture.h"

namespace optionssave {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f6d10;
static U wrapper,raw[29],methods[21],screen[4];
static U __fastcall Read(U owner,U,U* out,Text* key) {
    Check(owner==P(raw) && !std::strcmp(key->c_str(),"profile"));
    std::memset(out,0,20);
    blueprint32::Get(wrapper,out,"profile");
    return P(out);
}
static int __fastcall Integer(U owner,U,Text* key,int fallback) {
    Check(owner==P(raw) && !std::strcmp(key->c_str(),"profile.current") && !fallback);
    return 1+trial.i%3;
}
static void __fastcall Store(U owner,U,Text* key,U profile) {
    Check(owner==P(raw) && !std::strcmp(key->c_str(),"profile") && Word(profile+4)==5);
}
static void __cdecl Saved() { Save(); }
static void __stdcall Message(const char* text,const char* ok,U a,U b,U c,U d,U e,U f,U g,U h) {
    Check(!a && !b && !c && !d && !e && !f && !g && h);
    Prompt(text,ok);
}
struct Original {
    script32::State vm;
    U records[count][52]{};
    Original() {
        frontend32::Prepare();
        frontend32::localize=Lookup;
        wrapper=P(vm.wrapper);
        blueprint32::Run(vm,script);
        methods[4]=P(reinterpret_cast<void*>(Integer));
        methods[16]=P(reinterpret_cast<void*>(Read));
        methods[18]=P(reinterpret_cast<void*>(Store));
        methods[20]=0xac9040;
        raw[0]=P(methods);
        Word(0x18f1c90)=P(raw);
        Word(0x18ca5d0)=P(screen);
        Word(0x18f207c)=0;
        HookJump(0xacaa50,reinterpret_cast<void*>(Saved));
        HookJump(0xc88080,reinterpret_cast<void*>(Message));
        Check(Call(0xc5e2a0)==self);
        Word(self+0x20)=P(records);
        Word(self+0x24)=Word(self+0x28)=P(records+count);
        for (int j=0;j<count;++j) {
            U p=P(records[j]);
            Call(0xc5e1a0,{},{p});
            stats32::Init(*reinterpret_cast<Text*>(p+4),keys[j]);
            Word(p+0x20)=types[j];
            if (j==2) Word(p+0x5c)=1;
            else {
                if (j!=6) Word(p+0x60)=1;
                for (int k=0;k<3;++k) {
                    U choice[16]{};
                    stats32::Init(*reinterpret_cast<Text*>(choice),"");
                    stats32::Init(*reinterpret_cast<Text*>(choice+7),strings[k]);
                    choice[14]=numbers[k];
                    choice[15]=k!=1;
                    Call(0xc661c0,{0,P(choice),0,0,0,p+0xbc});
                    Call(0xc61530,{},{P(choice)});
                }
            }
        }
    }
    ~Original() {
        for (auto& v:records) Call(0xc61390,{},{P(v)});
        Word(self+0x20)=Word(self+0x24)=Word(self+0x28)=0;
        Call(0xc5e350);
        Word(0x18f1c90)=Word(0x18ca5d0)=0;
    }
    void Start(const std::string& input) {
        blueprint32::Run(vm,input);
        Byte(P(raw)+0x71)=trial.Block();
        raw[0x34/4]=trial.HasFile();
        Byte(0x18cf225)=trial.Restricted();
        screen[3]=8*trial.Views();
        for (int j=0;j<count;++j) {
            U p=P(records[j]);
            Byte(p)=trial.Changed(j);
            Byte(p+0xcd)=trial.Restart(j);
            Word(p+0x48)=trial.Index(j);
            Word(p+0x4c)=trial.Number();
            for (auto pos:{0x64,0x78}) {
                U ref[5]{};
                bool set=pos==0x64;
                bool active=set?trial.HasSet(j):trial.Filter(j);
                blueprint32::Get(wrapper,ref,active?(set?"set":"ignore"):"absent");
                Call(0x426620,{0,p+pos},{P(ref)});
                blueprint32::Release(ref);
            }
        }
    }
    void Apply() { Call(0xc61bf0,{},{self,U(trial.Force()),U(trial.ApplyFlag())}); }
    void SaveNow() { Call(0xc624f0); }
    void Dump() {
        Check(!vm.Top());
        blueprint32::Run(vm,"readback()");
        std::printf(" %s",blueprint32::Result(vm).c_str());
        for (auto& v:records) std::printf(" %d%d",int(Byte(P(v))),int(Byte(P(v)+0xcd)));
    }
};
} // namespace optionssave
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return optionssave::Run<optionssave::Original>(argc,argv);
}
