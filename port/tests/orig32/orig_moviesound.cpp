#include "orig32.h"
#include "../moviesound_fixture.h"

namespace moviesound {
static U table[6],object[1];
static U __cdecl Factory() { return Create()?P(object):0; }
static void __thiscall Release(U self) { Check(self==P(object)); Destroy(); }
static void __thiscall CallbackSet(U self,Callback fn,void* p) {
    Check(self==P(object) && (!fn || U(fn)==0xa704c0));
    Attach(fn,p);
}
static void __thiscall Play(U self) { Check(self==P(object)); Trace('B',1); }
static void __thiscall Halt(U self) { Check(self==P(object)); Trace('B',0); }
static void __thiscall Rate(U self,U rate) { Check(self==P(object)); Trace('R',rate); }
static void __cdecl Free(U* p,U size) { Check(p[0]==0x139c6d4 && !p[1] && size==48); }

struct Original {
    U data[12]={0x139c738,0x55};
    U p=P(data);
    ~Original() { Call(0xa702c0,{0,p}); }
    U Format() { return Call(0xa70350,{0,p}); }
    void SetSamples(Callback fn,void* arg) { Call(0xa70360,{0,p},{U(fn),P(arg)}); }
    void Alternate() { Call(0xa70390,{0,p},{U(Sample),P(&trial)}); }
    bool Open(U format,U channels,U rate) { return Call(0xa702e0,{0,p},{format,channels,rate})!=0; }
    void Close() { Call(0xa70330,{0,p}); }
    void Start() { Call(0xa703a0,{0,p}); }
    void Stop() { Call(0xa703d0,{0,p}); }
    void Pause(U mode) { Call(0xa70420,{0,p},{mode}); }
    void Query() {
        Trace('S',Call(0xa70410,{0,p}));
        Wide ticks=~Wide(0),frequency=0;
        Call(0xa70450,{0,p},{P(&ticks),P(&frequency)});
        Trace('T',ticks);
        Check(frequency==1000);
    }
};
static void Prepare() {
    table[0]=U(Release); table[1]=U(CallbackSet); table[2]=U(Play); table[3]=U(Halt); table[5]=U(Rate);
    object[0]=P(table);
    HookJump(0xb34ff0,reinterpret_cast<void*>(Factory));
    HookJump(0xf4067c,reinterpret_cast<void*>(Free));
    for (U address:{0xa701d0u,0xa70210u}) {
        U tag=0x139c704;
        Check(Call(address,{0,P(&tag)},{0})==P(&tag) && tag==0x139c6d4);
    }
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    moviesound::Prepare();
    return moviesound::Run<moviesound::Original>(argc,argv);
}
