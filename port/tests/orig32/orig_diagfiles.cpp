#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace diagfiles {
struct FileHost {
    using Handle=uint32_t;
    static constexpr Handle Invalid=~Handle(0);
    virtual ~FileHost()=default;
    virtual bool Launch(const wchar_t*,Handle,Handle&,Handle&)=0;
    virtual void Wait(Handle,Handle)=0;
    virtual void Close(Handle)=0;
    virtual bool GetInfo(const char*,bool,bool)=0;
    virtual Handle Open(const wchar_t*,Handle,Handle,Handle,Handle)=0;
    virtual bool Write(Handle,const void*,Handle,Handle&)=0;
    virtual void FileError()=0;
};
}
#include "../diagfiles_script.inc"

namespace diagfiles {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
static U exits[2],numExits;
static int __cdecl AtExit(U p) {
    if (numExits>=2) std::abort();
    exits[numExits++]=p;
    return 0;
}
static int __stdcall Launch(U app,const wchar_t* command,U sec,U threadSec,U inherit,U flags,
                           U env,U cwd,const U* startup,U* handles) {
    if (app || sec || threadSec || inherit || env || cwd || startup[0]!=68
        || handles[2] || handles[3]) std::abort();
    for (int i=1;i<17;++i) if (startup[i]) std::abort();
    return host.Launch(command,flags,handles[0],handles[1]);
}
static U __stdcall Wait(U process,U time) { host.Wait(process,time); return 258; }
static U __stdcall Close(U handle) { host.Close(handle); return 1; }
static U __stdcall Open(const wchar_t* text,U access,U share,U sec,U creation,U flags,U pattern) {
    if (sec || pattern) std::abort();
    return host.Open(text,access,share,creation,flags);
}
static int __stdcall Write(U handle,const char* text,U size,U* written,U overlapped) {
    if (overlapped) std::abort();
    return host.Write(handle,text,size,*written);
}
static U __cdecl Error(U out) {
    host.FileError();
    return Call(0x4058a0,{0,out},{P("")});
}
static void __cdecl Once() {}
static int __stdcall GetInfo(U,const char* path,U out,U archives,U platform) {
    if (out) std::abort();
    return host.GetInfo(path,archives,platform);
}
static const std::string* history;
static U __cdecl History(U out) {
    Word(out+0x18)=15;
    Word(out+0x14)=0;
    Word(out+4)=0;
    return Call(0x405770,{0,out},{P(history->data()),U(history->size())});
}
static void Add(const wchar_t* path) { Call(0x4cd690,{0,0,0,0,0,P(path)}); }
static void SetDirectory(const wchar_t* path) { Call(0x4cd760,{0,0,P(path)}); }
static void DxDiag() { Call(0x4cd7d0); }
static void Log(const char* app,const std::string& text) {
    U application[8]{};
    Word(0x18ca4dc)=P(application);
    Call(0x4058a0,{0,P(application+1)},{P(app)});
    history=&text;
    Call(0x4cd9d0);
    history=nullptr;
    Call(0x4034a0,{0,P(application+1)});
    Word(0x18ca4dc)=0;
}
static void Wide(U text) {
    U raw=Word(text+24)<8 ? text+4 : Word(text+4);
    if (Call(0x4ce3f0,{raw})!=Word(text+20)) std::abort();
    WideText(reinterpret_cast<const wchar_t*>(raw));
}
static void Show() {
    Wide(0x1527f48);
    for (U s=Word(0x18cd508);s!=Word(0x18cd50c);s+=28) Wide(s);
}
static void Reset() {
    Call(exits[1]);
    Call(exits[0]);
    if (Word(0x18cd508) || Word(0x18cd50c) || Word(0x18cd510)
        || Word(0x1527f5c) || Word(0x1527f60)!=7) std::abort();
}
static void Setup() {
    // No system command, file handle or live disk object reaches the runner.
    SetImport(0x10c5518,reinterpret_cast<void*>(Launch));
    SetImport(0x10c55ac,reinterpret_cast<void*>(Wait));
    SetImport(0x10c55bc,reinterpret_cast<void*>(Close));
    SetImport(0x10c5558,reinterpret_cast<void*>(Open));
    SetImport(0x10c5514,reinterpret_cast<void*>(Write));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0x4737d0,reinterpret_cast<void*>(GetInfo));
    HookJump(0x4a1ca0,reinterpret_cast<void*>(History));
    HookJump(0x523a70,reinterpret_cast<void*>(Error));
    HookJump(0xefdfec,reinterpret_cast<void*>(AtExit));
    Call(0x10654d0);
    Call(0x10654e0);
    if (numExits!=2 || exits[0]!=0x109ace0 || exits[1]!=0x109ad30) std::abort();
}
} // namespace diagfiles
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    diagfiles::Setup();
    diagfiles::Run(argc>1 ? std::atoi(argv[1]) : 256);
}
