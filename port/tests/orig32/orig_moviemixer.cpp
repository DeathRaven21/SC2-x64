#include "bvser.h"
#include "classic_locale.h"
#include "../moviemixer_fixture.h"
#include <windows.h>

namespace moviemixer {
using bvser32::Word;
template<class F> static U Address(F f) { return P(reinterpret_cast<void*>(f)); }
static constexpr U manager=0x1936e20;
static U slots[15],*mixer=slots,categories[16],*category=categories;
static U self;
static U __stdcall AvailableHost(U system,U* out) {
    Check(system==P(&mixer));
    *out=Available()?101:0;
    return 0;
}
static U __stdcall Open(U device,U name,U flags,U* info,U* out) {
    Check(device==101 && !name && info[0]==0x70 && info[11]==0xb34880 && info[17]==self);
    if (!Create(flags,info[1],info[3],info[4],info[5],info[6])) return 1;
    *out=102;
    return 0;
}
static U __stdcall Start(U device,int index,U stream,U paused,U* out) {
    Check(device==101 && stream==102);
    if (!Play(index,paused!=0)) return 1;
    *out=103;
    return 0;
}
static U __stdcall Lookup(U system,const char* name,U* out) {
    Check(system==P(&mixer));
    if (!Category(name)) return 1;
    *out=P(&category);
    return 0;
}
static U __stdcall ChannelGroup(U object,U* out) {
    Check(object==P(&category));
    if (!Group()) return 1;
    *out=104;
    return 0;
}
static U __stdcall Attach(U channel,U group) {
    Check(channel==103 && group==104);
    Event('S');
    return 0;
}
static U __stdcall GetMix(U channel,U* out) { Check(channel==103);Mix(out);return 0; }
static U __stdcall SetMix(U channel,U* values) { Check(channel==103);return !Set(values); }
static U __stdcall Stop(U channel) { Check(channel==103);Event('X');return 0; }
static U __stdcall Release(U stream) { Check(stream==102);Event('D');return 0; }
static U __stdcall Owner(U stream,U* out) { Check(stream==102);*out=self;return 0; }
static void __cdecl WriteLog(const char* text,...) { Log(text); }

static U __stdcall PauseChannel(U h,U paused) {
    Check(!h || h==103);
    Pause(bool(h),bool(paused));
    return 0;
}
static U __stdcall ContextSet(U h,U data) { Check(h==103 && data==self); return 0; }
static U __stdcall SetChannelCallback(U h,U fn) {
    Check(h==103 && fn==0xb34830);
    Event('K');
    return 0;
}
static U __stdcall VirtualStatus(U h,unsigned char* flag) {
    Check(h==103);
    *flag=IsVirtual();
    return 0;
}
static U __stdcall ChannelOwner(U h,U* data) { Check(h==103); *data=self; return 0; }
static U __cdecl Begin(U sa,U bytes,U fn,U p,U options,U id) {
    Check(!sa && !bytes && fn==0xb353a0 && options==4 && !id);
    self=p;
    return mode==14?0:118;
}
static U __stdcall Priority(U thread,int value) { Check(thread==118 && value==1); return 1; }
static U __stdcall Resume(U thread) { Check(thread==118); return 0; }
static U __stdcall WaitThread(U thread,U delay) { Check(thread==118 && delay==~0u); return 0; }
static U __stdcall CloseThread(U thread) { Check(thread==118); return 1; }
static void __stdcall Delay(U ms) { Check(ms==10);Word(self+0x14006c)=1; }
static void __stdcall Lock(U p) { Check(p!=0); }
void Prepare() {
    bvser32::Redirect();
    for (U slot:{0x10c5494u,0x10c5490u,0x10c5488u,0x10c5484u})
        SetImport(slot,reinterpret_cast<void*>(Lock));
    SetImport(0x10c551c,reinterpret_cast<void*>(Priority));
    SetImport(0x10c54a0,reinterpret_cast<void*>(Resume));
    SetImport(0x10c55ac,reinterpret_cast<void*>(WaitThread));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseThread));
    SetImport(0x10c54b0,reinterpret_cast<void*>(Delay));
    HookJump(0xf04b7d,reinterpret_cast<void*>(Begin));
    HookJump(0xe2c174,reinterpret_cast<void*>(PauseChannel));
    HookJump(0xe2ccf9,reinterpret_cast<void*>(ContextSet));
    HookJump(0xe2c6a3,reinterpret_cast<void*>(SetChannelCallback));
    HookJump(0xe2cac7,reinterpret_cast<void*>(VirtualStatus));
    HookJump(0xe2cd1b,reinterpret_cast<void*>(ChannelOwner));
    HookJump(0xe2add8,reinterpret_cast<void*>(Open));
    HookJump(0xe2aef2,reinterpret_cast<void*>(Start));
    HookJump(0xe2c653,reinterpret_cast<void*>(Attach));
    HookJump(0xe2c5dc,reinterpret_cast<void*>(GetMix));
    HookJump(0xe2c5ba,reinterpret_cast<void*>(SetMix));
    HookJump(0xe2c155,reinterpret_cast<void*>(Stop));
    HookJump(0xe2cd8a,reinterpret_cast<void*>(Release));
    HookJump(0xe2d7cb,reinterpret_cast<void*>(Owner));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(WriteLog));
    slots[7]=Address(AvailableHost);
    slots[14]=Address(Lookup);
    categories[15]=Address(ChannelGroup);
    Check(Call(0x50fd20)==manager);
}
struct Original {
    const char* args[10]{};
    U p;
    Original() {
        Word(0x16875a0)=Args(args);
        Word(0x16875a4)=P(args);
        Word(manager)=P(&mixer);
        Word(0x18ca774)=mode==13?0:1;
        p=Call(0xb34ff0);
        Check(!p || p==self);
    }
    ~Original() {
        if (p) Call(0xb35070,{0,p});
        Word(manager)=0;
        Word(0x18ca774)=0;
    }
    bool Ready() { return p!=0; }
    void SetRate(U rate) { Call(0xb35180,{0,p},{rate}); }
    void Bind(bool bind) { Call(0xb35140,{0,p},{bind?Address(Samples):0,bind?P(&pass):0}); }
    void Start() { Call(0xb350e0,{0,p}); }
    void Stop() { Call(0xb35110,{0,p}); }
    void Reset() { Call(0xb35170,{0,p}); }
    void Read(void* dst,U bytes) { Check(!Call(0xb34880,{},{102,P(dst),bytes})); }
    void Virtual(int type,int value) { Check(!Call(0xb34830,{},{103,U(type),U(value),0})); }
    void Tick() {
        Word(self+0x14006c)=0;
        Check(!Call(0xb353a0,{},{self}));
        Check(Word(self+0x14006c)==1);
    }
    int Buffered() { return int(Call(0xb34f90,{0,p})); }
};
} // namespace moviemixer

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    moviemixer::Prepare();
    int result=moviemixer::Run<moviemixer::Original>(argc,argv);
    Call(0x109c120);
    return result;
}
