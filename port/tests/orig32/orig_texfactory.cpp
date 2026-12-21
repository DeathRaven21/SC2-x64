#include "../texfactory_fixture.h"
#include "queues9.h"
#include <cstdarg>

static void __cdecl Log(const char* fmt,...) {
    va_list args;
    va_start(args,fmt);
    char text[512];
    std::vsnprintf(text,sizeof text,fmt,args);
    va_end(args);
    Warning(text);
}
struct Context {
    U vf,source,proxy;
    union { char buf[16]; char* ptr; };
    U length,capacity;
    const char* owner;
    U* control;
    const char *begin,*end;
    U options[8];
    void Dump() const {
        Fields(source,capacity<16 ? buf : ptr,U(end)-U(begin),options);
    }
};
static_assert(sizeof(Context)==0x54);
static void Apply(U source,const char* name,const U* o) {
    U dev10[0x13c/4]{0x13a79b4};
    dev10[0xd4/4]=P(&d10);
    dev10[0x50/4]=P((void*)Load10);
    Context c{};
    Call(0xb99d30,{0,0,0,0,P(&c)},{P(name)});
    c.source=source;
    std::memcpy(c.options,o,sizeof c.options);
    Call(0xb5abb0,{0,sizeof bytes},{P(&c.owner),P(bytes)});
    U t[2]{};
    Call(0xb9bdd0,{0,P(queues9::dev)},{P(t),P(&c)});
    reinterpret_cast<Context*>(t[0]+4)->Dump();
    Call(0xb99aa0,{P(t)});
    Call(0xbb0c20,{0,P(dev10)},{P(t),P(&c)});
    reinterpret_cast<Context*>(t[0]+4)->Dump();
    Call(0xb99aa0,{P(t)});
    c.Dump();
    Call(0xb99e50,{0,P(&c)});
}
#include "../texfactory_script.inc"
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    queues9::Init(&d9);
    SetImport(0x10c5a1c,(void*)Create);
    SetImport(0x10c5a54,(void*)Describe);
    SetImport(0x10c5a24,(void*)Load);
    SetImport(0x10c5a18,(void*)LoadCube);
    SetImport(0x10c5a34,(void*)LoadVolume);
    HookJump(0xb7d2b0,(void*)Log);
    int result=Run(argc>1 ? std::atoi(argv[1]) : 10);
    queues9::Finish();
    return result;
}
