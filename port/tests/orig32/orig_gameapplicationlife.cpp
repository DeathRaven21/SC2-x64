#include "classic_locale.h"
#include "bvser.h"
#include "../gameapplicationlife_fixture.h"

namespace applife {
using bvser32::Word;
static U inputTable[1],input=P(inputTable),loaderTable[7],loader=P(loaderTable);
static U windowTable[12],mainFrame=P(windowTable),otherFrame=P(windowTable);
static U mixTable[2],mixer=P(mixTable),mixerSlot,prefs[14];
static U Handle() { return P(&input); }
static U __cdecl NewInput(U context) {
    Check(Word(context+4)==1 && !Call(0xb94110,{0,context}));
    Event("input");
    return Word(0x18f3234)=Input()?Handle():0;
}
static void __thiscall Remove(U self,U deleting) { Check(self==Handle() && deleting==1);Event("remove"); }
static U __stdcall RestoreSaver(U cmd,U value,U data,U flags) {
    Check(cmd==0x11 && !data && !flags);Restore(value);return 1;
}
static U __stdcall Close(U h) { Check(h==5 || h==6);if (h==5) FileClose();else Mutex();return 1; }
static U __stdcall Unmap(U view) { Check(view==42);UnmapView();return 1; }
static U __stdcall Unclip(U ptr) { Check(!ptr);Clip();return 1; }
static void World() { Tracking(2);Event("world"); }
static void __thiscall StopFront(U self) { Check(self==0x18f6020);Frontend(); }
static void __stdcall StopUI(U self) { Check(self==Word(0x18ca5d0));Views(); }
static void StopScenes() { Check(!Word(0x18ca5d0));Scenes(); }
static U GetLoader() { return P(&loader); }
static void __thiscall StopLoader(U self) { Check(self==P(&loader));Loader(); }
static U MixerPtr() { Check(!Word(0x18ca4d8) && !Word(0x18ca588));return P(&mixerSlot); }
static void __stdcall DropMixer(U self) { Check(self==P(&mixer));Mix(); }
static void __thiscall Drop(U self) {
    Check(self==P(&mainFrame) || self==P(&otherFrame));
    Event(self==P(&mainFrame)?"primary":"second");
}
template<class T> U Address(T fn) { return P(reinterpret_cast<void*>(fn)); }
struct Original {
    Original() {
        SetImport(0x10c5868,reinterpret_cast<void*>(RestoreSaver));
        SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
        SetImport(0x10c5540,reinterpret_cast<void*>(Unmap));
        SetImport(0x10c5864,reinterpret_cast<void*>(Unclip));
        HookJump(0xb94190,reinterpret_cast<void*>(NewInput));
        HookJump(0xa81fd0,reinterpret_cast<void*>(World));
        HookJump(0xc4ab40,reinterpret_cast<void*>(StopFront));
        HookJump(0xa4c630,reinterpret_cast<void*>(StopUI));
        HookJump(0xb26490,reinterpret_cast<void*>(StopScenes));
        HookJump(0xa7eca0,reinterpret_cast<void*>(GetLoader));
        HookJump(0xa73550,reinterpret_cast<void*>(Movies));
        HookJump(0x433a30,reinterpret_cast<void*>(Graphics));
        HookJump(0x50fd20,reinterpret_cast<void*>(MixerPtr));
        HookJump(0xe20db0,reinterpret_cast<void*>(Finish));
        HookJump(0xacaa50,reinterpret_cast<void*>(Save));
        inputTable[0]=Address(Remove);
        loaderTable[6]=Address(StopLoader);
        windowTable[11]=Address(Drop);
        mixTable[1]=Address(DropMixer);
    }
    void Step(int argc,const char* const* argv) {
        Word(0x16875a0)=U(argc);Word(0x16875a4)=P(argv);
        U owner[0x98/4]{};
        owner[0x44/4]=Saver();
        owner[0x4c/4]=Main()?P(&mainFrame):0;
        owner[0x50/4]=Second()?P(&otherFrame):0;
        Check(bool(Call(0xc9d9d0,{},{P(owner)})&255)==Input() && owner[0x90/4]==Word(0x18f3234));
        if (Tracker()) {
            U ptr=owner[0x94/4]=Call(0xefe00e,{},{28});
            Word(ptr+8)=5;Word(ptr+12)=Mapped()?42:0;Word(ptr+24)=6;
        }
        Word(0x18ca5d0)=UI()?Call(0xefe00e,{},{4}):0;
        Word(0x18f0324)=Movie()?1:0;
        Word(0x18ca4d8)=owner[0x4c/4];
        Word(0x18ca588)=1;
        mixerSlot=Mixer()?P(&mixer):0;
        prefs[13]=File()?18:0;
        Word(0x18f1c90)=Prefs()?P(prefs):0;
        Call(0xc9da60,{0,P(owner)});
        Check(!Word(0x18f3234) && !Word(0x18f0324) && !mixerSlot);
    }
};
} // namespace applife
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    bvser32::Redirect();
    return applife::Run<applife::Original>(argc,argv);
}
