#include "orig32.h"
#include "../movieworker_fixture.h"
#include <cstring>

namespace worker {
using Entry=U(__stdcall*)(void*);
static U storage[9],source,pool[2]={0,0x678};
static U NextHandle() { return 0xabc; }
static Entry entry;
static void* __cdecl Allocate(U bytes,U heap,const char* name,U align) {
    Check(heap==pool[1] && bytes==sizeof(storage) && align==4 && !std::strcmp(name,"CriSmpMvDecodingThread"));
    std::memset(storage,0xce,sizeof storage);
    return storage;
}
static void __cdecl Release(void* p,U bytes) {
    Check(p==storage && bytes==sizeof(storage) && storage[0]==0x139c54c);
}
static U __cdecl StartThread(U sa,U bytes,Entry fn,void* arg,U flags,U* id) {
    Check(!sa && flags==4 && arg==storage && id==storage+7 && U(fn)==0xa6eb20);
    Check(storage[0]==0x139c564 && storage[1]==pool[1] && storage[2]==0xa717d0);
    Check(storage[3]==(NullSource()?0:P(&source)) && storage[6]==1 && !storage[8]);
    *id=43;
    entry=fn;
    return Begin(bytes)?NextHandle():0;
}
static U __stdcall Priority(U h,int value) { Check(h==NextHandle()); return SetPriority(value); }
static U __stdcall ResumeThread(U h) { Check(h==NextHandle()); Resume(); return 1; }
static U __stdcall ExitCode(U h,U* out) {
    Check(h==NextHandle()); Trace('A',active); *out=active?259:0; return 1;
}
static U __stdcall CloseHandle(U h) { Check(h==NextHandle()); Closed(); return 1; }
static void __stdcall Delay(U ms) { SleepFor(ms); }

struct Original {
    U address=P(storage);
    bool Start(bool empty,int mode) {
        U p=empty?0:P(&source);
        if (pass==0) {
            Check(Call(0xa71c10,{P(pool)},{p,U(mode)})==address);
            return storage[8]!=0;
        }
        return Call(0xa6ea70,{0,address},{0xa717d0,p,U(mode)})!=0;
    }
    void Stop() { Call(0xa6eaf0,{0,address}); }
    void Run() { Check(entry(storage)==0 && !storage[2] && !storage[3]); }
    bool Active() { return Call(0xa6eb00,{0,address})!=0; }
    bool Running() { return storage[5]!=0; }
    U Iterations() { return storage[4]; }
    void Close() { Call(0xa6ea40,{0,address}); Check(!storage[8]); }
};
static int __thiscall Sample(void* p,U context) {
    Check(p==&source && context==0x1689270);
    Original obj;
    return Decode(obj);
}
static void Prepare() {
    HookJump(0xf40736,reinterpret_cast<void*>(Allocate));
    HookJump(0xf4067c,reinterpret_cast<void*>(Release));
    HookJump(0xf04b7d,reinterpret_cast<void*>(StartThread));
    HookJump(0xf4fe20,reinterpret_cast<void*>(Sample));
    SetImport(0x10c55bc,reinterpret_cast<void*>(CloseHandle));
    SetImport(0x10c551c,reinterpret_cast<void*>(Priority));
    SetImport(0x10c54a0,reinterpret_cast<void*>(ResumeThread));
    SetImport(0x10c549c,reinterpret_cast<void*>(ExitCode));
    SetImport(0x10c54b0,reinterpret_cast<void*>(Delay));
    U base=0x139c564;
    Check(Call(0xa6e990,{0,P(&base)},{0})==P(&base) && base==0x139c54c);
}
} // namespace worker
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    worker::Prepare();
    return worker::Run<worker::Original>(argc,argv);
}
