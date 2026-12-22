#include "maui_frame.h"
#include "../uimanagerframes_fixture.h"

namespace mauitest {
struct Client {
    U* methods=slots;
    U unused[0x108/4-1]{},handle=4321;
    U slots[0x198/4+1]{},handlers[2]{},count=0,queries=0,n=0,j=0;
    Client() { slots[0x198/4]=P(reinterpret_cast<void*>(Size)); }
    static void __thiscall Size(Client* self,int* x,int* y) {
        int call=int(++self->queries);
        *x=int(self->n*7+self->j*67)+call;
        *y=400-int(self->n+self->j)-call;
    }
    static void __thiscall Push(Client* self,U handler) {
        Check(self->count<2 && handler);
        if (!self->count) Check(Word(handler)==0x1398728);
        self->handlers[self->count++]=handler;
    }
    static U __thiscall Pop(Client* self,U destroy) {
        Check(!(destroy&255) && self->count);
        return self->handlers[--self->count];
    }
    static void Prepare() {
        HookJump(0xccde50,reinterpret_cast<void*>(Push));
        HookJump(0xccde70,reinterpret_cast<void*>(Pop));
    }
};
struct Original : FrameRoot {
    U m=Call(0xa4c470),weak[2]{};
    U table[5]{0,0,0,0,P(reinterpret_cast<void*>(Cancel))},drag[2]{P(table),0};
    Client windows[4];
    static void __thiscall Cancel(U*) { std::puts("cancel"); }
    U Frame(U head) const { return Word(m+8)==Word(m+12)?0:Word(Word(m+8)+8*head); }
    void Begin(U n,U count) {
        Word(0x18ca654)=userVM;
        // The x86 loop reads the inactive first slot on a zero-head reset.
        Word(m+0x18)=0;
        Check(Reinitialize());
        Check(Word(m+0x30)==userVM);
        Check(!std::strcmp(reinterpret_cast<char*>(0x18ed658+254*28+4),"UnknownFE"));
        for (U j=0;j<count;++j) {
            windows[j].n=n;
            windows[j].j=j;
            Check(Call(Slot(m,1),{0,m},{P(&windows[j]),0})==j);
        }
    }
    bool Reinitialize() { return Call(Slot(m,0),{0,m})&255; }
    void TrackCursor() {
        U p=Call(Slot(m,14),{0,m});
        Check(p && Word(p)==0x138e000);
        Call(0xa4e380,{P(weak),p});
        Check(weak[0]==p+4);
    }
    bool Reset(bool value) {
        U L=value?userVM:0;
        bool result=Call(Slot(m,2),{0,m},{L})&255;
        Check(!weak[0] && !weak[1]);
        Check(Word(m+0x30)==L && !Call(0x98d560) && !Call(0x98d570));
        Check(!Byte(0x18ca545) && !Call(0x9b6d80));
        return result;
    }
    void Verify(U count,bool fail) {
        Check((Call(Slot(m,3),{0,m})&255)==bool(count));
        Check((Word(m+12)-Word(m+8))/8==count);
        if (!fail) Check(Word(0x18f25b0)==Frame(0));
        for (U i=0;i<count;++i) {
            U f=Frame(i);
            auto& window=windows[i];
            if (fail && i+1==count) { Check(!f && window.count==1);continue; }
            Check(f && Word(f+0xfc)==8 && Word(Word(f+0x134)+4)==1);
            Check(window.count==2 && window.handlers[1]==Word(f+0x140));
            Check(Word(Word(f+0x140)+0x2c)==P(&window));
        }
    }
    void Resize(U head,int w,int h) { Call(Slot(m,9),{0,m},{head,U(w),U(h)}); }
    void Clear(int head) { Call(Slot(m,8),{0,m},{U(head)}); }
    void Rebuild(U head) {
        Call(Slot(m,17),{0,m},{head});
        if (U f=Frame(head)) Check(Word(f+0xe0)-Word(f+0xdc)==12);
    }
    bool Beat() { return Call(Slot(m,6),{0,m})&255; }
    void Pause(bool value) { Call(Slot(m,7),{0,m},{U(value)}); }
    void Capture(U head) {
        U f=Frame(head);
        Call(0x9b7070,{},{Word(f+0x140),1});
        Call(0x9b6c00,{},{f});
        U event[15]{};
        Call(0x983120,{P(event)});
        event[6]=34;
        Call(0x98d580,{0,0,0,0,P(drag)},{P(event)});
        Check(Call(0x98d570)==34 && Call(0x9b6d80));
    }
    void Finish() {
        Call(0xa4c4f0);
        for (auto& window:windows) Check(!window.count);
        Check(!joystick[0x44/4] && !joystick[0x34/4]);
        Word(0x18ca654)=Word(0x18f25b0)=0;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    mauitest::PrepareFrame();
    mauitest::Client::Prepare();
    for (unsigned f:{0x1086070u,0x98d280u,0x1085f40u,0x1085f60u,0xa4d9a0u,0xa4dbd0u}) Call(f);
    for (unsigned f=0x1085f80;f<=0x1086060;f+=16) Call(f);
    Call(0x1087430);
    Call(0x108aef0);
    int result=mauitest::ManagerCases<mauitest::Original>(argc,argv);
    Call(0x10bc830);
    Call(0x10b9d70);
    Call(0x10b9480);
    mauitest::FinishFrame();
    return result;
}