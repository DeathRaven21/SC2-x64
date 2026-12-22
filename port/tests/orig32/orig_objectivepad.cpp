#include "objective_panel.h"
#include "../objectivepad_fixture.h"

namespace objectivepad {
static Scene* otherScene;
static void __cdecl ShowScene(U p) {
    if (p==otherScene->Address()) Secondary(true);
    else objectivepanel::Show(p);
}
static void __cdecl HideScene(U p) {
    if (p==otherScene->Address()) Secondary(false);
    else objectivepanel::Hide(p);
}
constexpr U aliases[]{0xbf37e0,0xbf39a0,0xbf3a70};
static void Register(const char* name,U p) {
    for (U j=0;j<3;++j) if (p==aliases[j]) { mainmenu::Add(name,j+7);return; }
    Check(false);
}
static void __fastcall Select(U address,U,U yes,U notify) {
    Check(notify==1);
    Checked(Index(address),yes!=0);
    Byte(address+0x95)=yes!=0;
}
static void __cdecl HideGestures() { Gestures(false); }
static void __cdecl ShowGestures() { Gestures(true); }
struct Original : objectivepanel::Original {
    Scene other;
    explicit Original(U i) : objectivepanel::Original(i) {
        for (int k=0;k<Count;++k) {
            controls[k].Init(ControlName(k).c_str());
            controls[k].Flag(0x9d)=1;
        }
        otherScene=&other;
        other.Reset(i%3!=2,i%5!=4);
        Byte(P(session)+0x4be)=i%5==1;
        session[0x4c0/4]=U(-1);
        Byte(0x18ca540)=1;
        Byte(0x18f253c)=0;
        Word(0x18f252c)=i%3?controls[Nav].Address():0;
        Word(0x18f50a0)=i%4!=2?other.Address():0;
        Byte(0x18f50a4)=i%3!=2;
        Byte(0x18f50a5)=1;
        Word(0x18f4378)=0;
        Word(0x18ca770)=reinterpret_cast<U>(ShowScene);
        Word(0x18ca66c)=reinterpret_cast<U>(HideScene);
    }
    void Initialize() { Call(0xbecbd0); }
    void Dispatch(int action,int button,int type,int y,int axis,bool source) {
        U event[16]{};
        event[0]=U(type);
        event[10]=U(axis);
        event[11]=U(y)<<16;
        event[14]=U(button);
        U origin=source?controls[Details].Address():0;
        U result=Call(aliases[action],{},{origin,P(event),0,0,0,0,0,0,15});
        Check((result&255)==1);
    }
    void Dump() {
        objectivepanel::Original::Dump();
        U checked=0,enabled=0;
        for (int j:{int(Button),Button+1,Button+2,Button+3,int(Row),Row+1,Row+2}) {
            checked=2*checked+controls[j].Flag(0x95);
            enabled=2*enabled+controls[j].Flag(0x9d);
        }
        U p=Word(0x18f252c);
        Flags(Byte(0x18f253c),int(Word(0x18f437c)),int(Word(0x18f4378)),other.Visible(),
              Byte(0x18f50a4),Byte(0x18f50a5),p?Index(p):-1,checked,enabled);
    }
    void Stop() {
        objectivepanel::Original::Stop();
        Check(!Byte(0x18f253c));
        Word(0x18f50a0)=Word(0x18f252c)=0;
    }
};
} // namespace objectivepad

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    using namespace objectivepad;
    objectivepanel::Prepare();
    frontend32::registration=Register;
    frontend32::focus=[](U p) { Focused(Index(p));Word(0x18f252c)=p; };
    frontend32::refresh=[](U p) { Refresh(Index(p),Byte(p+0x9d)); };
    HookJump(0xb1f4e0,reinterpret_cast<void*>(Select));
    HookJump(0xb1f590,reinterpret_cast<void*>(frontend32::Refresh));
    HookJump(0xbfaeb0,reinterpret_cast<void*>(objectivedetail::Open));
    HookJump(0xc28290,reinterpret_cast<void*>(HideGestures));
    HookJump(0xc283f0,reinterpret_cast<void*>(ShowGestures));
    HookJump(0xbe0920,reinterpret_cast<void*>(Pause));
    return Exercise<objectivepad::Original>(argc,argv);
}