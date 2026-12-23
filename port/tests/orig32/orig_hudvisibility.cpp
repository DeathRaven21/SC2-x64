#include "frontend_scene.h"
#include "../hudvisibility_fixture.h"

namespace hudvisibility {
using frontend32::Word;
using frontend32::Byte;
static constexpr U scenes[LayerCount]{0x18f3d98,0x18f3f48,0x18f3e10,0x18f50a0,0x18f4e2c,0x18f4e30,
    0x18f48a4,0x18f4f78,0x18f4470,0x18f3a08,0x152b8a4};
static constexpr U flags[LayerCount]{0x18f3da8,0x18f3f88,0x18f3e15,0x18f50a4,0x18f4e34,0,
    0x18f489c,0x18f505c,0x18f4480,0,0x152b8a8};
static constexpr U requested[ActionCount]{0x18f37fd,0x18f4588,0x18f4a68,0x18f334c,0x18f6d58,0x18f7400,
    0x18f4250,0x18f3e15,0x18f33d8,0x18f3d14,0x18f50a4,0x18f4e34,0x18cae00,0,0,0,0};
static U world[32]{};
static U __thiscall Controls(U) { return P(world); }
template<U N> static void __stdcall Act(U value) {
    bool show=(value&255)!=0;
    if (requested[N]) Byte(requested[N])=show;
    Trace(N,show);
}
template<U N> static void __fastcall RegisterAct(U value) { Act<N>(value); }
static void __stdcall Current(U owner) { Check(owner==0x18f3e10);Trace(Refresh,true); }
static void __cdecl Change(U value) { Trace(Input,(value&255)!=0); }
template<class T> static void Hook(U address,T f) { HookJump(address,reinterpret_cast<void*>(f)); }
static void Prepare() {
    bvser32::Redirect();
    Hook(0xbd0ad0,Act<Build>);
    Hook(0xbfa7c0,Act<Research>);
    Hook(0xc08d10,Act<Score>);
    Hook(0xbc16a0,Act<Chat>);
    Hook(0xc5ed90,Act<Options>);
    Hook(0xc5edc0,Act<Options>);
    Hook(0xc8c6b0,Act<Saves>);
    Hook(0xbed5a0,Act<Goals>);
    Hook(0xbe59d0,Act<Select>);
    Hook(0xbc3c30,RegisterAct<Commands>);
    Hook(0xbe1d00,Act<Menu>);
    Hook(0xc1bda0,RegisterAct<Box>);
    Hook(0xc16b60,RegisterAct<Map>);
    Hook(0xc87f20,Act<Dialog>);
    Hook(0xc89450,Act<Movie>);
    Hook(0xc89e70,Act<Replays>);
    Hook(0xbe6530,Current);
    Word(0x18f24c8)=P(reinterpret_cast<void*>(Change));
    Word(0x18f4494)=0;
    Word(0x18ca66c)=Word(0x18ca770)=0;
}
struct Original {
    Trial t;
    frontend32::Scene panel[LayerCount];
    frontend32::Control left,right;
    U session[0x568/4]{},methods[32]{},manager=P(methods);
    explicit Original(Trial trial):t(trial) {
        Word(0x18ca63c)=P(session);
        Word(0x18ca5d0)=P(&manager);
        methods[0x38/4]=P(reinterpret_cast<void*>(Controls));
        Byte(P(session)+0x4bc)=t.ReplayMode();
        Byte(P(session)+0x560)=t.Hidden();
        Byte(0x18ca540)=t.Controller();
        Byte(0x18f6d7c)=1;
        Byte(0x18f3d15)=0;
        Word(0x18f3dd0)=right.Address();
        Word(0x18f3dcc)=left.Address();
        Reset();
    }
    void Reset() {
        Byte(P(world)+0x5c)=1;
        Byte(0x18f3b25)=Byte(0x18f25ac)=0;
        left.Flag(0x78)=right.Flag(0x78)=1;
        for (U i=0;i<LayerCount;++i) {
            panel[i].Reset(t.Visible(i),t.Active(i));
            Word(scenes[i])=t.Attached(i)?panel[i].Address():0;
            if (flags[i]) Byte(flags[i])=t.Requested(i);
        }
        for (U i=0;i<ActionCount;++i)
            if (requested[i]) Byte(requested[i])=t.Requested(i+LayerCount);
    }
    void Restore() { Call(0xbe03a0); }
    void NIS(bool state) { Call(0xbe00e0,{},{U(state)}); }
    void Hide() { Call(0xbe0490); }
    void Inspect() {
        U visible=0,active=0;
        for (U i=0;i<LayerCount;++i) {
            visible|=U(panel[i].Visible())<<i;
            if (flags[i]) active|=U(Byte(flags[i]))<<i;
        }
        State(visible,active,Byte(0x18f3b25),Byte(0x18f25ac),Byte(P(world)+0x5c),left.Flag(0x78),right.Flag(0x78));
    }
};
} // namespace hudvisibility

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    hudvisibility::Prepare();
    return hudvisibility::Run<hudvisibility::Original>(argc,argv);
}
