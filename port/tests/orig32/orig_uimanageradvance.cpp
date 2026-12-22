#include "maui_frame.h"
#include "statvalues.h"
#include "../uimanageradvance_fixture.h"

namespace mauitest {
struct Original : FrameRoot {
    static U __cdecl Renderer() { return 1; }
    static U __cdecl Device() {
        static U vt[12]{},self=P(vt);
        vt[11]=P(reinterpret_cast<void*>(Show));
        return P(&self);
    }
    static void __thiscall Show(U,U visible) { std::printf("cursor%u ",visible&255); }
    static U __thiscall Driver(U) {
        static U state[6]{},client[11]{};
        client[10]=P(state);
        return P(client);
    }
    static void Prepare() {
        static U vt[3]{},host=P(vt);
        vt[2]=P(reinterpret_cast<void*>(Driver));
        Word(0x18f3238)=P(&host);
        HookJump(0x4332a0,reinterpret_cast<void*>(Device));
        HookJump(0x9e2b20,reinterpret_cast<void*>(Renderer));
    }
    U m=Call(0xa4c470);
    U root[2]{},marker[16]{};
    stats32::Engine stats{};
    void Begin(U i) {
        Call(0x40b790,{},{P(&stats)});
        stats.mFrame=int((i&4)?0x7fffffffu:i);
        root[0]=root[1]=P(marker);
        marker[0]=marker[1]=P(root);
        marker[12]=Bits(-1.f);
        Word(0x18efe30)=P(root);
        Word(0x18efe34)=1;
        if (i%4) {
            Word(m+0x30)=userVM;
            Run("__EngineStats={}");
            for (U j=1;j<i%4;++j) {
                U slot[2]{};
                Create(slot);
                Check(slot[0]);
                Call(0xa4e2e0,{m+8,0,P(slot)});
                Call(0x9999f0,{P(slot)});
            }
        }
        if (i&1) {
            Run("cursor={} assert(_c_CreateCursor(cursor,nil,false)==cursor) SetCursor(cursor)");
            Check(Call(Slot(m,14),{0,m}));
        }
    }
    void Step(U i,float seconds) {
        auto& a=*stats32::Lookup(stats,"counter");
        auto& b=stats32::GetFloat(stats,"size");
        auto& c=stats32::GetString(stats,"stage");
        stats32::SetInt(a,int(i%17)-7);
        stats32::SetFloat(b,float(i%75)/8);
        stats32::SetText(c,i%2?"loading":"ready");
        stats32::SetMode(a,pulseModes[i%3]);
        stats32::SetMode(b,pulseModes[(i+1)%3]);
        stats32::SetMode(c,pulseModes[(i+2)%3]);
        stats.mLogging=i%3!=1;
        if (U cursor=Call(Slot(m,14),{0,m})) {
            Byte(cursor+0x44)=1;
            Byte(cursor+0x45)=!(i&2);
        }
        int top=vm.Top();
        U old=Word(0x18cb204);
        Word(0x18cb204)=P(&stats);
        Call(Slot(m,5),{0,m},{Bits(seconds)});
        Word(0x18cb204)=old;
        Check(vm.Top()==top);
        U n=a.mHistory.begin?U(a.mHistory.end-a.mHistory.begin):0;
        Trace(i,Word(m+0x98),marker[9],stats.mFrame,a.mValue,a.mPrevValue,
              n,n?U(a.mHistory.end[-1].frame):0,n?Bits(a.mHistory.end[-1].value):0);
    }
    void Finish() {
        Call(0xa4c4f0);
        Call(0x40b8b0,{0,0,0,0,P(&stats)});
        Word(0x18efe30)=Word(0x18efe34)=0;
    }
};
} // namespace mauitest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    mauitest::PrepareFrame();
    mauitest::Original::Prepare();
    for (unsigned f:{0x1086070u,0x98d280u,0x1085f40u,0x1085f60u,0xa4d9a0u,0xa4dbd0u}) Call(f);
    for (unsigned f=0x1085f80;f<=0x1086060;f+=16) Call(f);
    Call(0x1087430);
    Call(0x108aef0);
    int result=mauitest::AdvanceCases<mauitest::Original>(argc,argv);
    Call(0x10bc830);
    Call(0x10b9d70);
    Call(0x10b9480);
    mauitest::FinishFrame();
    return result;
}