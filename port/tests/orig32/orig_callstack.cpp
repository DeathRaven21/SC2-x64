#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <string>

namespace stacktest {
struct StackFrame { uintptr_t instruction,stack,frame,cursor; };
struct CallstackHost {
    virtual ~CallstackHost()=default;
    virtual void SetOptions(uint32_t)=0;
    virtual bool Initialize(bool)=0;
    virtual void MarkProcess(const char*)=0;
    virtual void Cleanup()=0;
    virtual void Capture(StackFrame&)=0;
    virtual bool Next(StackFrame&)=0;
    virtual bool Symbol(uintptr_t,uint32_t&,char*,unsigned)=0;
    virtual bool Source(uintptr_t,std::string&,uint32_t&,uint32_t&)=0;
    virtual bool Undecorate(const char*,char*,unsigned,uint32_t)=0;
};
}
#include "../callstack_script.inc"
namespace stacktest {
static U& Word(U p) { return *reinterpret_cast<U*>(p); }
static U atExit;
static int __cdecl AtExit(U p) {
    if (atExit || p!=0x109ad70) std::abort();
    atExit=p;
    return 0;
}
static void __cdecl Once(U key,U proc) {
    if (key!=0x18ca4a4 || proc!=0x4ce420) std::abort();
    Call(proc);
}
static U __stdcall Options(U value) { host.SetOptions(value); return 0; }
static U __stdcall Process() { return 17; }
static U __stdcall Thread() { return 43; }
static int __stdcall Initialize(U process,U path,U modules) {
    if (process!=17 || path) std::abort();
    return host.Initialize(modules!=0);
}
static U __stdcall Mark(U security,U initial,const char* name) {
    if (security || initial) std::abort();
    host.MarkProcess(name);
    return 1;
}
static int __stdcall Cleanup(U process) {
    if (process!=17) std::abort();
    host.Cleanup();
    return 1;
}
static int __stdcall Next(U machine,U process,U thread,U* frame,U context,U read,U table,
                          U module,U translate) {
    if (machine!=0x14c || process!=17 || thread!=43 || context || read || table!=11
        || module!=13 || translate || frame[2]!=3 || frame[8]!=3 || frame[11]!=3) std::abort();
    StackFrame f{frame[0],frame[9],frame[6],frame[12]};
    int result=host.Next(f);
    frame[0]=f.instruction;
    frame[12]=f.cursor;
    return result;
}
static int __stdcall Name(U process,U address,U* offset,U* symbol) {
    if (process!=17 || symbol[0]!=0x18) std::abort();
    return host.Symbol(address,*offset,reinterpret_cast<char*>(symbol+5),symbol[4]);
}
static int __stdcall Source(U process,U address,U* offset,U* info) {
    if (process!=17 || info[0]!=0x14) std::abort();
    if (!host.Source(address,host.file,info[2],*offset)) return 0;
    info[3]=P(host.file.c_str());
    return 1;
}
static U __stdcall UndecorateHost(const char* p,char* out,U n,U flags) {
    return host.Undecorate(p,out,n,flags) ? U(std::strlen(out)) : 0;
}
static int __cdecl Print(char* p,size_t n,const char* format,va_list args) {
    return _vsnprintf(p,n,format,args);
}
static void Setup() {
    HookJump(0xefdfec,reinterpret_cast<void*>(AtExit));
    HookJump(0x47b920,reinterpret_cast<void*>(Once));
    HookJump(0xf21edc,reinterpret_cast<void*>(Print));
    SetImport(0x10c559c,reinterpret_cast<void*>(Process));
    SetImport(0x10c5574,reinterpret_cast<void*>(Thread));
    SetImport(0x10c5aa8,reinterpret_cast<void*>(Options));
    SetImport(0x10c5aac,reinterpret_cast<void*>(Initialize));
    SetImport(0x10c555c,reinterpret_cast<void*>(Mark));
    SetImport(0x10c5ab0,reinterpret_cast<void*>(Cleanup));
    SetImport(0x10c5ab4,reinterpret_cast<void*>(Next));
    Word(0x10c5a9c)=11;
    Word(0x10c5a98)=13;
    SetImport(0x10c5aa0,reinterpret_cast<void*>(Name));
    SetImport(0x10c5aa4,reinterpret_cast<void*>(Source));
    SetImport(0x10c5ab8,reinterpret_cast<void*>(UndecorateHost));
}
static void Init() { Call(0x4ce730); }
static void Shutdown() { Call(0x4ce820); }
static unsigned Capture(unsigned n,void** f) { return Call(0x4ce8f0,{},{n,P(f)}); }
static const char* Data(U* s) {
    return reinterpret_cast<const char*>(s[6]<16 ? P(s+1) : s[1]);
}
static std::string Take(U* s) {
    std::string out(Data(s),s[5]);
    Call(0x4034a0,{0,P(s)});
    return out;
}
static void Symbol(U a) {
    U s[18]{};
    Call(0x4cef90,{P(s)});
    if (Call(0x4ceac0,{0,0,0,0,P(s),a})&255)
        std::printf("sym%08x,%s,%u,%s,%u,%u ",s[0],Data(s+1),s[8],Data(s+9),s[16],s[17]);
    else std::printf("missing ");
    Call(0x4cefb0,{0,0,0,0,P(s)});
}
static std::string Undecorate(const char* p,bool shortName) {
    U s[7]{};
    Call(0x4cec80,{0,0,0,0,0,P(p)},{P(s),U(shortName)});
    return Take(s);
}
static std::string Format(int n,void* const* f) {
    U s[7]{};
    Call(0x4cedc0,{},{P(s),U(n),P(f)});
    return Take(s);
}
static std::string Exception(int n,void* const* f) {
    U s[50]{};
    Call(0x405270,{0,0,0,0,P(s)},{P("test"),P(f),U(n)});
    std::string out(reinterpret_cast<const char*>(Call(0x405350,{0,P(s)})));
    if (out!=reinterpret_cast<const char*>(Call(0x405350,{0,P(s)}))) std::abort();
    Call(0x405210,{0,0,0,0,P(s)});
    Call(0x405120,{},{P(s),P("captured")});
    out+=" / ";
    out+=reinterpret_cast<const char*>(Call(0x405350,{0,P(s)}));
    Call(0x405210,{0,0,0,0,P(s)});
    return out;
}
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    stacktest::Setup();
    stacktest::Run(argc>1 ? std::atoi(argv[1]) : 256);
    if (stacktest::atExit) Call(stacktest::atExit);
}
