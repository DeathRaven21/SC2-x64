#include "orig32.h"
#include "vector_unwind.h"
#include "../movielocal_fixture.h"

namespace movielocal {
static U object[22];
static bool live;
static void* __cdecl New(U bytes,U heap,const char* tag,U align) {
    Check(bytes==88 && heap==71 && !std::strcmp(tag,"CriSmpMvFileReaderLoc") && align==4 && !live);
    std::memset(object,0,sizeof object);
    live=true;
    return object;
}
static void __cdecl Delete(U* p,U bytes) {
    Check(live && bytes==88 && p==object && *p==0x1335ffc);
    live=false;
}
static void* __cdecl Work(U heap,U n,const char* name,U align) {
    Check(heap==71);
    return Allocate(n,name,align);
}
static void __cdecl Release(U heap,void* p) { Check(heap==71); Free(p); }
static void __cdecl Bytes(const Config* c,U* n) { *n=WorkSize(*c); }
static void __cdecl Shutdown() { Trace('X'); }
static int __cdecl NewBinder(void** p) { *p=Binder();return *p ? 0:1; }
static int __cdecl NewLoader(void** p) { *p=Loader();return *p ? 0:1; }
static void __cdecl BindWorkspace(void* p,const char* path,U* n) { *n=BindBytes(p,path); }
static void __cdecl BindPoll(U id,int* out) { *out=Bound(id); }
static void __cdecl FileLength(void* p,const char* path,Wide* n) { *n=Size(p,path); }
static void __cdecl LoadPoll(void* p,int* out) { *out=Loaded(p); }
static void __cdecl Received(void* p,Wide* n) { *n=LoadBytes(p); }

struct Original {
    U reader=0;
    Original() {
        Check(Call(0xa6f040,{0},{0})==~0u && !Call(0xa6ec40,{0},{P(&source)}));
    }
    ~Original() { Check(!live && !vector32::Read(0x18ca5ec)); }
    int Init(const Config* cfg) { return int(Call(0xa6f040,{P(cfg)},{71})); }
    void End() { Call(0xa6f130); }
    bool Create() {
        reader=Call(0xa6f170,{P(&source)},{71});
        if (reader) Check(reader==P(object) && object[0]==0x139c604 && object[1]==71);
        return reader!=0;
    }
    void Destroy() { Call(0xa6ed50,{0,reader}); }
    void State() {
        Trace('c',Call(0xa6efb0,{0,reader}));
        Trace('n',Call64(0xa6efc0,{0,reader}));
        Trace('f',Call64(0xa6f030,{0,reader}));
        Trace('t',object[16]+(Wide(object[17])<<32));
        Trace('p',object[12]+(Wide(object[13])<<32));
    }
    void Open() { Call(0xa6eda0,{0,reader},{P(filename)}); }
    void Close() { Call(0xa6ee30,{0,reader}); }
    void Read(Wide n) { Call(0xa6ee70,{0,reader},{P(dest),U(n),U(n>>32)}); }
    void Seek(Wide off,U mode) { Call(0xa6efd0,{0,reader},{U(off),U(off>>32),mode}); }
    U OpenStatus() { return Call(0xa6eeb0,{0,reader}); }
    U ReadStatus() { return Call(0xa6ef30,{0,reader}); }
};
static void Prepare() {
    HookJump(0xf40736,reinterpret_cast<void*>(New));
    HookJump(0xf4067c,reinterpret_cast<void*>(Delete));
    HookJump(0xf411da,reinterpret_cast<void*>(Work));
    HookJump(0xf412bd,reinterpret_cast<void*>(Release));
    HookJump(0xf46cd8,reinterpret_cast<void*>(Bytes));
    HookJump(0xf4709e,reinterpret_cast<void*>(Initialize));
    HookJump(0xf47023,reinterpret_cast<void*>(Shutdown));
    HookJump(0xf4408a,reinterpret_cast<void*>(NewBinder));
    HookJump(0xf46967,reinterpret_cast<void*>(NewLoader));
    HookJump(0xf448f8,reinterpret_cast<void*>(DestroyBinder));
    HookJump(0xf467b8,reinterpret_cast<void*>(DestroyLoader));
    HookJump(0xf45a27,reinterpret_cast<void*>(Mode));
    HookJump(0xf421d5,reinterpret_cast<void*>(BindWorkspace));
    HookJump(0xf453f6,reinterpret_cast<void*>(Bind));
    HookJump(0xf44410,reinterpret_cast<void*>(Unbind));
    HookJump(0xf43088,reinterpret_cast<void*>(BindPoll));
    HookJump(0xf44bce,reinterpret_cast<void*>(FileLength));
    HookJump(0xf46614,reinterpret_cast<void*>(Load));
    HookJump(0xf4587d,reinterpret_cast<void*>(LoadPoll));
    HookJump(0xf45eaf,reinterpret_cast<void*>(Received));
    U base=0;
    Check(Call(0xa6ec10,{0,P(&base)},{0})==P(&base) && base==0x1335ffc);
}
} // namespace movielocal
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    movielocal::Prepare();
    return movielocal::Run<movielocal::Original>(argc,argv);
}
