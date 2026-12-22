#include "frontend_scene.h"
#include "blueprint.h"
#include "../optionsvalues_fixture.h"

namespace optionsvalues {
using frontend32::Word;
using frontend32::Byte;
using stats32::Text;
constexpr U self=0x18f6d10;
static U wrapper,prefs,vt[8];
static int trial;
static U __cdecl Lua() { return wrapper; }
static U __cdecl Prefs() { return P(&prefs); }
static void __cdecl Profile(Text* name) { Check(!std::strcmp(name->c_str(),"Default")); }
static bool Path(const Text* path,const char* key) {
    return "profile.profiles."+std::to_string(1+trial%3)+".options."+key==path->c_str();
}
static int __fastcall Integer(U owner,U,const Text* key,int fallback) {
    Check(owner==P(&prefs));
    if (!std::strcmp(key->c_str(),"profile.current")) { Check(!fallback);return 1+trial%3; }
    if (Path(key,"number")) return trial%5==2?fallback:(trial+3)%8-4;
    if (Path(key,"slider")) return trial%5==0?fallback:(trial+10)%81-33;
    Check(Path(key,"unused"));
    return fallback;
}
static int __fastcall Boolean(U owner,U,const Text* key,int fallback) {
    Check(owner==P(&prefs));
    if (Path(key,"flag")) return trial%5==3?fallback:trial%7==3;
    Check(Path(key,"other"));
    return fallback;
}
static U __fastcall String(U owner,U,Text* out,const Text* key,const Text* fallback) {
    Check(owner==P(&prefs) && Path(key,"string"));
    constexpr const char* keys[]{"","first key","a much longer string option","repeat","repeat"};
    stats32::Init(*out,trial%5==1?fallback->c_str():keys[trial/2%5]);
    return P(out);
}
struct Original {
    script32::State vm;
    frontend32::Scene scenes[pageCount];
    frontend32::Control controls[pageCount][items];
    Original() {
        frontend32::Prepare();
        stats32::PrepareValues(true);
        wrapper=P(vm.wrapper);
        prefs=P(vt);
        vt[3]=P(reinterpret_cast<void*>(Boolean));
        vt[4]=P(reinterpret_cast<void*>(Integer));
        vt[7]=P(reinterpret_cast<void*>(String));
        Word(0x18f207c)=0;
        HookJump(0xac1100,reinterpret_cast<void*>(Lua));
        HookJump(0xac9c00,reinterpret_cast<void*>(Profile));
        HookJump(0xaca9b0,reinterpret_cast<void*>(Prefs));
        blueprint32::Run(vm,script);
        Check(Call(0xc5e2a0)==self);
        for (int i=0;i<pageCount;++i) {
            scenes[i].Reset(true,true);
            Word(self+(i?4+i*4:0))=scenes[i].Address();
            for (int j=0;j<items;++j) {
                auto& e=controls[i][j];
                e.Init(names[j]);
                e.data[21]=j==3 || j==4?17:j==5?2:6;
                scenes[i].Add(e);
            }
        }
    }
    ~Original() { Call(0xc5e350); }
    int Id(U c) {
        for (int i=0;i<pageCount;++i) for (int j=0;j<items;++j)
            if (controls[i][j].Address()==c) return i*items+j;
        Check(!c);
        return -1;
    }
    void Load(int i) {
        trial=i;
        for (auto& row:controls) for (auto& e:row) e.data[20]=~U(0);
        Byte(0x18ca540)=i&1;
        blueprint32::Run(vm,Script(i));
        Call(0xc5ef90,{},{self});
        Check(!vm.Top());
    }
    static const char* Str(U p) { return reinterpret_cast<Text*>(p)->c_str(); }
    static int Type(U p) { return int(Call(0x50d8a0,{0,p})); }
    void Dump() {
        for (auto v=Word(self+0x20);v!=Word(self+0x24);v+=208) {
            Value(Str(v+4),Str(v+0x24),Word(v+0x20),Word(v+0x40),Word(v+0x44),
                  Word(v+0x48),Word(v+0x4c),Word(v+0x50),Word(v+0x54),Word(v+0x58),
                  Id(Word(v+0x5c)),Id(Word(v+0x60)),Type(v+0x64),Type(v+0x78),Type(v+0x8c),
                  Str(v+0xa0),Byte(v),Byte(v+0xcc),Byte(v+0xcd));
            for (auto c=Word(v+0xc0);c!=Word(v+0xc4);c+=64)
                Choice(Str(c),Str(c+0x1c),Word(c+0x38),Byte(c+0x3c));
        }
        for (auto& row:controls) for (auto& e:row) std::printf(" %d",int(e.data[20]));
        std::printf(" %s",blueprint32::Result(vm).c_str());
    }
};
} // namespace optionsvalues
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return optionsvalues::Run<optionsvalues::Original>(argc,argv);
}
