#pragma once
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <limits>

namespace appcase {
using U=std::uint32_t;
static unsigned trial,rounds,frames,events,idles,queries;
static bool resourceStopped,input,gui,extra,post;
static std::int64_t ticks;
static bool quiet;
static void Check(bool value) {
    if (!value) {
        std::fprintf(stderr,"MohoApp check failed in trial %u round %u frame %u\n",trial,rounds,frames);
        std::abort();
    }
}
static void Emit(char ch) { if (!quiet) std::putchar(ch); }
static void Exit(unsigned mode);
static void Request(float milliseconds);
static void Stages();
static bool Consume(int code,unsigned message,unsigned key);
static bool Running();
static void Exercise();
static bool Begin() {
    Check(!input);
    Emit('B');
    return input=trial%4!=2;
}
static void End() { Check(input);Emit('E');input=false; }
static void StartGui() { Check(!gui);Emit('G');gui=true; }
static void Version(int major,int minor,bool debug) {
    Check(major==2 && minor==4 && !debug);
    Emit('V');
}
static void Construct() { Check(gui);Emit('C'); }
static void Destroy() { Emit('D'); }
static void StopGui() { Check(gui);Emit('X');gui=false; }
static bool Platform(unsigned& id) {
    Emit('p');
    id=(trial%17==1 || trial%17==2)?1:2;
    return trial%17!=2;
}
static void Notice(const wchar_t* title,const wchar_t* message,unsigned flags) {
    Check(flags==0x40000 && !std::wcscmp(title,L"Old OS Version") && !std::wcscmp(message,
          L"This application requires Windows NT, 2000, XP, or newer, to operate.\n"
          L"Windows 95, 98, and ME are not supported."));
    Emit('M');
}
static BOOL WINAPI Affinity(HANDLE,PDWORD_PTR available,PDWORD_PTR all) {
    *available=UINT32_C(0x101)<<(trial%8);
    *all=~DWORD_PTR{};
    return TRUE;
}
static DWORD_PTR WINAPI Pin(HANDLE,DWORD_PTR mask) {
    Check(mask==DWORD_PTR(1)<<(trial%8));
    Emit('a');
    return 1;
}
static HANDLE WINAPI CreateWait(LPSECURITY_ATTRIBUTES a,BOOL manual,BOOL initial,LPCWSTR name) {
    Check(!a && !manual && !initial && !name);
    Emit('[');
    return reinterpret_cast<HANDLE>(0x876);
}
static BOOL WINAPI CloseWait(HANDLE handle) {
    Check(handle==reinterpret_cast<HANDLE>(0x876));
    Emit(']');
    return TRUE;
}
static BOOL WINAPI NoSignal(HANDLE) { std::abort(); }
static DWORD WINAPI Wait(DWORD count,const HANDLE* handles,DWORD timeout,DWORD wake,DWORD flags) {
    Check(count==1 && handles[0]==reinterpret_cast<HANDLE>(0x876) && wake==0x4ff && flags==6);
    std::printf("w%lx",timeout);
    if ((trial+frames)%4==0) ticks+=15123;
    return WAIT_TIMEOUT;
}
static bool Block() { Emit('b');return trial%2; }
static bool Initialize() {
    Emit('I');
    Stages();
    for (unsigned i=0;i<7;++i) {
        int code=i==6?-1:0;
        unsigned message=i==0?0xff:i==1?0x102:0x100+(i%2);
        unsigned key=i==2?0x5a:i==3?0x5d:0x5b+(i%2);
        Emit(Consume(code,message,key)?'+':'-');
    }
    return trial%17!=3;
}
static void DeniedExit(unsigned status) {
    Check(status==1 && trial%17==3);
    Emit('!');
}
static void FloatControl(unsigned value,unsigned mask) {
    Check(value==0x20000 && mask==0x30000 && Running());
    Emit('f');
}
static void Sleep(unsigned ms,bool alertable) {
    Check(alertable && !ms && ++rounds<10);
    events=(rounds+trial)%4;
    idles=(rounds*trial)%3;
    extra=(rounds+trial)%5==0;
    Emit('s');
}
static bool Pending() {
    Check(++queries<200);
    Emit('?');
    return events!=0;
}
static void Dispatch() {
    Check(events>0);
    --events;
    Emit('d');
    if (trial%23==5 && !post) Exit(0);
}
static bool Idle() {
    Emit('i');
    if (trial%23==9 && !post) Exit(1);
    if (extra) { ++events;extra=false; }
    if (!idles) return false;
    --idles;
    return true;
}
static void StageTick(bool after) { Emit(after?'o':'e'); }
static void Frame() {
    Check(Running() && ++frames<=6);
    Emit('T');
    ticks+=trial%3277;
    switch ((trial+frames)%12) {
    case 0: break;
    case 1: Request(-1.f);Request(0.f);break;
    case 2: Request(1.75f);ticks+=1000;Request(4.f);break;
    case 3: Request(1.f);ticks+=100000;break;
    case 4: Request(4294967296.f);break;
    case 5: Request(4294967808.f);break;
    case 6: Request(std::numeric_limits<float>::quiet_NaN());break;
    case 7: Request(0.f);break;
    case 8: Request(150.f);ticks+=777;Request(25.f);Request(130.f);break;
    case 9: Request(2147483648.f);break;
    default: Request(float((trial+1223)*77%1021)*0.125f);break;
    }
    ticks+=trial%1909;
    if (frames==1+trial%5) {
        Exit((trial/3)%3);
        Check(!Running());
    }
}
static void Shutdown() {
    Emit('Q');
    post=true;
    events=trial%3;
    idles=trial%2;
}
static int Run(unsigned count) {
    for (trial=0;trial<count;++trial) {
        ticks=0x100000080ll+trial*5;
        rounds=frames=events=idles=queries=0;
        resourceStopped=input=gui=post=extra=false;
        std::printf("%u ",trial);
        Exercise();
        Check(!input && !gui && resourceStopped==(trial%17>1));
        std::putchar('\n');
    }
    return 0;
}
} // namespace appcase
