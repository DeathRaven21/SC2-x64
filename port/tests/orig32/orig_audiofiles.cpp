#include "orig32.h"
#include "../audiofiles_fixture.h"
#include <cstdarg>
namespace filetest {
static U handle;
struct Stream {
    U *slots;
    char *first,*pos,*end;
    static void __thiscall Destroy(Stream* self,int flag) {
        Check(flag==1);
        Closed();
        delete self;
    }
    static int64_t __thiscall Seek(Stream*,U mode,U origin,int64_t pos) { return Sought(mode,origin,pos); }
    static U __thiscall Read(Stream*,char* dst,U count) { return SlowRead(dst,count); }
    Stream() : first(bytes),pos(bytes),end(bytes+length) {
        static U methods[]={P(reinterpret_cast<void*>(Destroy)),0,P(reinterpret_cast<void*>(Seek)),
                           P(reinterpret_cast<void*>(Read))};
        slots=methods;
    }
};
static void __cdecl Once(U,U) {}
static U __stdcall Query(U,const char* path,U* props,U archives,U platform) {
    props[1]=length;
    return Info(path,archives,platform);
}
static U* __cdecl Make(U* out,const char* path) {
    *out=Opened(path) ? P(new Stream) : 0;
    return out;
}
static void* __cdecl Resize(void* p,size_t n) { return std::realloc(p,n); }
static void __stdcall Guard(U address) { Check(address==0x18ca430); }
static void __cdecl Print(const char* format,...) {
    va_list args;
    va_start(args,format);
    char buf[192];
    std::vsnprintf(buf,sizeof(buf),format,args);
    va_end(args);
    Log(buf);
}
static void Init() {
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0x4737d0,reinterpret_cast<void*>(Query));
    HookJump(0x475190,reinterpret_cast<void*>(Make));
    HookJump(0xbbb800,reinterpret_cast<void*>(Resize));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Print));
    *reinterpret_cast<unsigned char*>(0x18ca781)=1;
    SetImport(0x10c5488,reinterpret_cast<void*>(Guard));
    SetImport(0x10c5484,reinterpret_cast<void*>(Guard));
}
static int Open(const char* path,U& size) {
    U user=P(&handle);
    int result=Call(0x50f600,{},{P(path),0,P(&size),P(&handle),P(&user)});
    Check(result ? user==P(&handle) && !handle : !user && handle);
    return result;
}
static int Close() { int result=Call(0x50f6a0,{},{handle,0}); handle=0; return result; }
static int Read(void* out,U count,U& read) { return Call(0x50f6c0,{},{handle,P(out),count,P(&read),0}); }
static int Seek(U pos) { return Call(0x50f730,{},{handle,pos,0}); }
static void* Allocate(U n) { return reinterpret_cast<void*>(Call(0x50f5c0,{},{n,0})); }
static void* Grow(void* p,U n) { return reinterpret_cast<void*>(Call(0x50f5d0,{},{P(p),n,0})); }
static void Release(void* p) { Call(0x50f5f0,{},{P(p),0}); }
static void Report(U n) {
    auto* stats=reinterpret_cast<U*>(0x18ca7b0);
    for (U i=0;i<5;++i) stats[i]=n+i;
    Call(0x50f770,{},{P("fixture")});
}
} // namespace filetest
#include "../audiofiles_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return filetest::Run(argc>1 ? std::atoi(argv[1]) : 1024);
}
