#include "bvser.h"
#include "../movieplayer_fixture.h"

namespace movieplayer {
using bvser32::Word;
static constexpr U handle=0x1781,context=0x1689270;
static U threadTable[4],thread,appTable[44],app,disk[24],vfsTable[4],vfs,device[3];
static void Validate(U codec,U e) { Check(codec==handle && e==context); }
static U __cdecl Device() { return P(device); }
static U __cdecl Empty() { return 0; }
static U* __thiscall ResolvePath(U self,U* out,const char* path,U info) {
    Check(self==P(&vfs) && !info);
    auto* name=Resolve(path);
    std::memset(out,0,28);
    std::strcpy(reinterpret_cast<char*>(out+1),name);
    out[5]=U(std::strlen(name));
    out[6]=15;
    return out;
}
extern "C" __attribute__((used)) U* __cdecl CopyMovie(U* out,const char* name) {
    Check(!std::strcmp(name,"resolved.usm"));
    out[0]=out[1]=0;
    out[2]=P(testMemory);
    out[3]=P(testMemory+100);
    return out;
}
static __attribute__((naked)) void Copy() {
    asm volatile("pushl 4(%esp); pushl %esi; call _CopyMovie; addl $8,%esp; ret");
}
static U __stdcall OpenFile(U,U* text,U) {
    Check(!std::strcmp(reinterpret_cast<char*>(text+1),"resolved.usm"));
    Loaded(true);
    return handle;
}
static U __stdcall OpenBuffer(U,U,U,U,U start,U end) {
    Check(start==P(testMemory) && end-start==100);
    Loaded(false);
    return handle;
}
static U __stdcall MakeThread(U codec,U hint) {
    Check(codec==handle && hint==(Stream()?5u:3u));
    Begin();
    return P(&thread);
}
static void __thiscall Release(U self) { Check(self==P(&thread)); CloseThread(); }
static U __thiscall RestartWorker(U self,U callback,U codec,U hint) {
    Check(self==P(&thread) && callback==0xa717d0);
    CloseThread();
    return MakeThread(codec,hint);
}
static void __thiscall StopWorker(U self) { Check(self==P(&thread)); }
static U __thiscall Working(U self) { Check(self==P(&thread)); return Active(); }
static void __thiscall Destroy(U p,U e) { Validate(p,e);Closed(); }
static void __thiscall PrepareMovie(U p,U e) { Validate(p,e);movieplayer::Prepare(); }
static void __thiscall PumpHost(U p,U e) { Validate(p,e);Pump(); }
static U __thiscall Query(U p,U e) { Validate(p,e);return Status(); }
static U __thiscall Info(U p,U* out,U e) {
    Validate(p,e); Trace('I');
    out[0]=Tracks();out[6]=Width();out[7]=Height();out[11]=Rate();out[12]=Total();
    return 1;
}
static U __stdcall CreatePlanes(U p) {
    Check(Word(p+0x64)==Width() && Word(p+0x68)==Height());
    Trace('L');
    return mode!=2;
}
static void __thiscall Audio(U p,U track,U e) { Validate(p,e);Trace('A',track); }
static void __thiscall SetTrack(U p,U track,U e) { Validate(p,e);Trace('T',track); }
static void __thiscall Mode(U p,U n,U e) { Validate(p,e);Trace('M',n); }
static void __thiscall BeginPlay(U p,U e) { Validate(p,e); Start(); }
static void __thiscall PauseMovie(U p,U value,U e) { Validate(p,e);Trace('z',value); }
static void __thiscall StopPlay(U p,U e) { Validate(p,e);Stop(); }
static void __thiscall UpdateHost(U p,U e) { Validate(p,e);Update(); }
static int __thiscall Ready(U p,U e) { Validate(p,e);return FrameReady(); }
static void __thiscall Skip(U p,U* info,U e) {
    Validate(p,e);
    for (U i=0;i<16;++i) Check(!info[i]);
    Take(false);
}
static void __thiscall Caption(U p,char* data,U cap,U e) { Validate(p,e);Subtitle(data,cap); }
extern "C" __attribute__((used)) void __cdecl DisplayMovie(U p) {
    Word(p+0xb4)=1;
    Take(true);
}
static __attribute__((naked)) void Present() {
    asm volatile("pushl %eax; call _DisplayMovie; addl $4,%esp; ret");
}
static void __stdcall Delay(U ms) { Check(!ms); Trace('y'); }
static void __thiscall Before(U self) { Check(self==P(&app)); Trace('V'); }
struct Original {
    U p=0;
    Original() {
        Check(Call(0xa73220,{},{P(&p)})==P(&p));
        Check(p && Word(p)==0x139c99c && Word(p+4)==0x139c9ec);
        Check(device[1]==p+8 && device[2]==p+8);
        Word(p+0x6c)=Word(p+0x70)=0;
    }
    ~Original() {
        Call(0xa73150,{0,p},{1});
        Check(device[1]==P(device+1) && device[2]==P(device+1));
    }
    bool Open(const char* name,bool stream,int subtitle,int audio) {
        return (Call(0xa72370,{0,p},{P(name),stream,U(subtitle),U(audio)})&255)!=0;
    }
    void Close() { Call(0xa72720,{0,p}); }
    void SetTrack(int n) { Call(0xa72b90,{0,p},{U(n)}); }
    void Play(int n) { Call(0xa72870,{0,p},{U(n)}); }
    void Stop() { Call(0xa72980,{0,p}); }
    void Pause(bool value) { Call(0xa728e0,{0,p},{value}); }
    void Restart() { Call(0xa72910,{0,p}); }
    void Update(bool value) { Call(0xa72a60,{0,p},{value}); }
    void Caption() {
        U out=Call(0xa72bb0,{0,p});
        Text(reinterpret_cast<char*>(Word(out+24)<16?out+4:Word(out+4)));
    }
    void Query() {
        Trace('l',Call(0xa729d0,{0,p})&255);
        Trace('e',Call(0xa729e0,{0,p})&255);
        Metadata(Call(0xa72ca0,{0,p}),Call(0xa72cb0,{0,p}),Call(0xa72fc0,{0,p}),float(CallF(0xa72fd0,{0,p})));
    }
};

static void Setup() {
    bvser32::Redirect();
    U base=0;
    Call(0xa71780,{0,P(&base)});
    Check(base==0x139c94c);
    base=0;
    Check(Call(0xa71790,{0,P(&base)},{0})==P(&base) && base==0x139c94c);
    device[1]=device[2]=P(device+1);
    threadTable[0]=U(Release); threadTable[1]=U(RestartWorker);
    threadTable[2]=U(StopWorker); threadTable[3]=U(Working);
    thread=P(threadTable);
    appTable[43]=U(Before);
    app=P(appTable);
    Word(0x18f3238)=P(&app);
    vfsTable[3]=U(ResolvePath);
    vfs=P(vfsTable);
    disk[22]=P(&vfs);
    Word(0x18ca488)=P(disk);
    Word(0x18f0324)=0x123;
    SetImport(0x10c54b0,reinterpret_cast<void*>(Delay));
    HookJump(0x4332a0,reinterpret_cast<void*>(Device));
    HookJump(0x47b920,reinterpret_cast<void*>(Empty));
    HookJump(0x475220,reinterpret_cast<void*>(Copy));
    HookJump(0xa71ab0,reinterpret_cast<void*>(OpenFile));
    HookJump(0xa71b10,reinterpret_cast<void*>(OpenBuffer));
    HookJump(0xa71c10,reinterpret_cast<void*>(MakeThread));
    HookJump(0xa71f50,reinterpret_cast<void*>(CreatePlanes));
    HookJump(0xa72cc0,reinterpret_cast<void*>(Present));
    HookJump(0xf502a0,reinterpret_cast<void*>(Info));
    HookJump(0xf50370,reinterpret_cast<void*>(SetTrack));
    HookJump(0xf50130,reinterpret_cast<void*>(Audio));
    HookJump(0xf529a0,reinterpret_cast<void*>(PrepareMovie));
    HookJump(0xf52a20,reinterpret_cast<void*>(PumpHost));
    HookJump(0xf4f4b0,reinterpret_cast<void*>(Query));
    HookJump(0xf50160,reinterpret_cast<void*>(Mode));
    HookJump(0xf529e0,reinterpret_cast<void*>(BeginPlay));
    HookJump(0xf4ff20,reinterpret_cast<void*>(PauseMovie));
    HookJump(0xf4fed0,reinterpret_cast<void*>(StopPlay));
    HookJump(0xf51b10,reinterpret_cast<void*>(UpdateHost));
    HookJump(0xf53590,reinterpret_cast<void*>(Ready));
    HookJump(0xf53440,reinterpret_cast<void*>(Skip));
    HookJump(0xf503a0,reinterpret_cast<void*>(Caption));
    HookJump(0xf4f450,reinterpret_cast<void*>(Destroy));
}
} // namespace movieplayer
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    movieplayer::Setup();
    return movieplayer::Run<movieplayer::Original>(argc,argv);
}
