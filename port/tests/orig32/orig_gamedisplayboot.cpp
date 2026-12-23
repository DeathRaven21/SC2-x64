#include "classic_locale.h"
#include "display_options.h"
#include "display_fixture.h"
#include "../gamedisplaysetup_fixture.h"

namespace displaysetup {
using bvser32::Word;
static U prefTable[5],prefs=P(prefTable),deviceTable[3],device=P(deviceTable),app[0x98/4];
static display32::Context32 active;
static Bounds bounds;
static unsigned char& Flag(U a) { return *reinterpret_cast<unsigned char*>(a); }
static U __cdecl Preferences() { return P(&prefs); }
static int __thiscall Read(U self,const stats32::Text* key,int fallback) {
    Check(self==P(&prefs));
    return Pref(key->c_str(),fallback);
}
static stats32::Text* __cdecl ReadString(stats32::Text* out,const char* name) {
    stats32::Init(*out,Text(name));return out;
}
static U __stdcall MakeWindow(U owner,const stats32::Text* title,U max,const int* p,display32::Context32* mode) {
    Check(owner==P(app));
    return Create(title->c_str(),max,p[0],p[1],*mode,Flag(0x18cad4e));
}
static U __thiscall ActiveMode(U self) {
    Check(self==P(&device));
    Active();
    active.vertexProfile=Vertex();active.pixelProfile=Pixel();
    return P(&active);
}
static void __stdcall Options(U windowed) { Register(bool(windowed&255)); }
static U __stdcall Nearest(int x,int y,U flags) {
    Check(flags==2);bounds=Monitor(x,y);
    return 0x821;
}
static U __stdcall GetBounds(U monitor,U* out) {
    Check(monitor==0x821 && *out==40);
    std::memcpy(out+1,&bounds,sizeof(bounds));return 1;
}
struct Original {
    displayoptions32::Aliases aliases;
    Original() {
        prefTable[4]=P(reinterpret_cast<void*>(Read));
        deviceTable[2]=P(reinterpret_cast<void*>(ActiveMode));
        Word(0x18f3238)=P(&device);
        HookJump(0xaca9b0,reinterpret_cast<void*>(Preferences));
        HookJump(0xac6ca0,reinterpret_cast<void*>(Integer));
        HookJump(0xac7010,reinterpret_cast<void*>(ReadString));
        HookJump(0xc9c320,reinterpret_cast<void*>(MakeWindow));
        HookJump(0xc9ce00,reinterpret_cast<void*>(Options));
        HookJump(0xa73180,reinterpret_cast<void*>(Movie));
        SetImport(0x10c5870,reinterpret_cast<void*>(Nearest));
        SetImport(0x10c586c,reinterpret_cast<void*>(GetBounds));
    }
    void Init(int argc,const char* const* argv) {
        Word(0x16875a0)=U(argc);Word(0x16875a4)=P(argv);
        Flag(0x151dc44)=Allow();
        Flag(0x18cad4e)=0;
        bool ok=Call(0xc9ce40,{},{P(app)})&255;
        Result(ok,Flag(0x18cad4e),Flag(0x151dc44),Flag(0x18ca476));
    }
};
} // namespace displaysetup
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    stats32::PrepareValues();
    std::setvbuf(stdout,nullptr,_IONBF,0);
    return displaysetup::Run<displaysetup::Original>(argc,argv);
}
