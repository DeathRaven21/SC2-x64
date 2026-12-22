#include "bvser.h"
#include "../moviedummy_fixture.h"

namespace moviedummy {
using bvser32::Word;
static U player,depth,event,timer,thread,lock;
static void __stdcall Init(U p) { Check(!lock); lock=p;player=p-0x2001c; }
static void __stdcall Release(U p) { Check(!depth && p==lock);lock=player=0; }
static void __stdcall Enter(U p) { Check(p==lock && !depth);++depth; }
static void __stdcall Leave(U p) { Check(p==lock && depth==1);--depth; }
static U __stdcall Event(U a,U b,U c,U d) {
    Check(!a && !b && !c && !d);
    return event=mode==0 ? 0:71;
}
static U __stdcall Timer(U n,U res,U ev,U user,U flags) {
    Check(n==10 && !res && ev==event && !user && flags==0x21);
    return timer=mode==1 ? 0:81;
}
static U __stdcall Kill(U t) { Check(timer && t==timer);timer=0;return 0; }
static U __cdecl Begin(U sec,U n,U fn,U ctx,U flags,U id) {
    Check(!sec && !n && fn==0xa70d00 && ctx==player && flags==4 && !id);
    return thread=mode==2 ? 0:87;
}
static U __stdcall Time() { return Clock(); }
static U __stdcall Priority(U h,U n) { Check(h==thread && n==2);return 1; }
static U __stdcall Resume(U h) { Check(h==thread);return 1; }
static U __stdcall Wait(U h,U delay) {
    Check(delay==~0u);
    if (h==event) Word(player+0x20040)=1;
    else Check(h==thread && Word(player+0x20040)==1);
    return 0;
}
static U __stdcall Close(U h) {
    if (h==thread) thread=0;
    else { Check(h==event && !timer); event=0; }
    return 1;
}
static U __cdecl Read(void* ctx,U channels,float* const* planes,U n) {
    Check(depth==1);
    for (U i=0;i<6;++i) Check(P(planes[i])==player+0x1c+0x4000*i);
    return Samples(ctx,channels,planes,n);
}
struct Original {
    U p=Call(0xa70a10);
    Original() { Check(p==player); }
    ~Original() {
        if (p) Call(0xa70ad0,{0,p});
        Check(!event && !timer && !thread && !lock && !player);
    }
    bool Ready() const { return p!=0; }
    void Start() { Call(0xa70b70,{0,p}); }
    void Stop() { Call(0xa70ba0,{0,p}); }
    void SetRate(U n) { Call(0xa70c10,{0,p},{n}); }
    void Reset() { Call(0xa70c00,{0,p}); }
    void Bind(bool active) { Call(0xa70bd0,{0,p},{active?U(Read):0,P(&calls)}); }
    void Tick() {
        Word(p+0x20040)=0;
        Check(!Call(0xa70d00,{},{p}) && Word(p+0x20040)==1);
    }
};
static void Prepare() {
    bvser32::Redirect();
    SetImport(0x10c5494,reinterpret_cast<void*>(Init));
    SetImport(0x10c5490,reinterpret_cast<void*>(Release));
    SetImport(0x10c5488,reinterpret_cast<void*>(Enter));
    SetImport(0x10c5484,reinterpret_cast<void*>(Leave));
    SetImport(0x10c5570,reinterpret_cast<void*>(Event));
    SetImport(0x10c58fc,reinterpret_cast<void*>(Timer));
    SetImport(0x10c5904,reinterpret_cast<void*>(Kill));
    SetImport(0x10c5900,reinterpret_cast<void*>(Time));
    HookJump(0xf04b7d,reinterpret_cast<void*>(Begin));
    SetImport(0x10c551c,reinterpret_cast<void*>(Priority));
    SetImport(0x10c54a0,reinterpret_cast<void*>(Resume));
    SetImport(0x10c55ac,reinterpret_cast<void*>(Wait));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    U base=0;
    Call(0xa70930,{0,P(&base)});
    Check(base==0x139c7ec);
    base=0;
    Check(Call(0xa70940,{0,P(&base)},{0})==P(&base) && base==0x139c7ec);
}
} // namespace moviedummy
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    moviedummy::Prepare();
    return moviedummy::Run<moviedummy::Original>(argc,argv);
}
