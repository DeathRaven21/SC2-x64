#include "bvser.h"
#include "classic_locale.h"
#include "../voicebuffer_fixture.h"
#include <windows.h>

namespace voicebuffer {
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
    Check(device==101 && !name && info[0]==0x70 && info[11]==0xb35440 && info[17]==self);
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

void Prepare() {
    bvser32::Redirect();
    SetImport(0x10c5494,reinterpret_cast<void*>(InitializeCriticalSection));
    SetImport(0x10c5490,reinterpret_cast<void*>(DeleteCriticalSection));
    SetImport(0x10c5488,reinterpret_cast<void*>(EnterCriticalSection));
    SetImport(0x10c5484,reinterpret_cast<void*>(LeaveCriticalSection));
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
    std::vector<U> storage=std::vector<U>(0x40030/4,0x77777777);
    Original() {
        static const char* args[]{"voice","/NoSteamAudio"};
        Word(0x16875a0)=mode==2?2:1;
        Word(0x16875a4)=P(args);
        Word(manager)=mode?P(&mixer):0;
        self=P(storage.data());
        Check(Call(0xb35470,{0,0,0,0,0,self})==self);
    }
    ~Original() {
        Call(0xb356c0,{self});
        Check(!Word(self+0x40010) && !Word(self+0x40014));
        Word(manager)=0;
    }
    void Write(const void* src,U bytes) {
        U buffer[]{0,0,P(src),P(src)+bytes};
        Call(0xb357a0,{bytes,0,0,0,self},{P(buffer)});
    }
    void Read(void* dst,U bytes,bool callback) {
        if (callback) Check(!Call(0xb35440,{},{102,P(dst),bytes}));
        else Call(0xb35710,{bytes,0,0,0,self},{P(dst)});
    }
};
} // namespace voicebuffer

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    voicebuffer::Prepare();
    int result=voicebuffer::Run<voicebuffer::Original>(argc,argv);
    Call(0x109c120);
    return result;
}
