#include "orig32.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
namespace regtest {
struct RegistryHost {
    using Key=uint32_t;
    virtual ~RegistryHost()=default;
    virtual bool Open(Key,const char*,Key,Key&)=0;
    virtual bool Create(Key,const char*,Key,Key&)=0;
    virtual bool Read(Key,const char*,void*,Key&)=0;
    virtual bool Write(Key,const char*,Key,const void*,Key)=0;
    virtual void Close(Key)=0;
    virtual void Log(const char*)=0;
};
}
#include "../platregistry_script.inc"

namespace regtest {
static U __stdcall Open(U root,const char* subkey,U options,U access,U* out) {
    if (options) std::abort();
    return host.Open(root,subkey,access,*out) ? 0 : 7;
}
static U __stdcall Create(U root,const char* subkey,U reserved,U cls,U options,U access,
                          U security,U* out,U disposition) {
    if (reserved || cls || options || security || disposition) std::abort();
    return host.Create(root,subkey,access,*out) ? 0 : 7;
}
static U __stdcall Read(U key,const char* name,U reserved,U type,void* data,U* n) {
    if (reserved || type) std::abort();
    return host.Read(key,name,data,*n) ? 0 : 7;
}
static U __stdcall Write(U key,const char* name,U reserved,U type,const void* data,U n) {
    if (reserved) std::abort();
    return host.Write(key,name,type,data,n) ? 0 : 7;
}
static U __stdcall Close(U key) { host.Close(key); return 0; }
static void __cdecl Log(const char* fmt,const char* path) {
    char text[320];
    std::snprintf(text,sizeof text,fmt,path);
    host.Log(text);
}
static void CheckBuffer() {
    U storage[4]{};
    Call(0x4cf690,{37,0,0,0,0,P(storage)});
    Call(0x4cf690,{9,0,0,0,0,P(storage)});
    std::vector<char> bytes(9,0);
    for (unsigned pos:{1u,10u,0u}) {
        char fill=char(42+pos);
        unsigned count=pos==1 ? 3 : 7;
        Call(0x4cf750,{P(&fill)},{P(storage),storage[1]+pos,count});
        bytes.insert(bytes.begin()+pos,count,fill);
        if (storage[2]-storage[1]!=bytes.size()
            || std::memcmp(reinterpret_cast<void*>(storage[1]),bytes.data(),bytes.size())) std::abort();
    }
    Call(0x413af0,{0,0,0,0,P(storage)});
}
static void Setup() {
    // No original registry entry is backed by a system call.
    SetImport(0x10c500c,reinterpret_cast<void*>(Create));
    SetImport(0x10c5010,reinterpret_cast<void*>(Write));
    SetImport(0x10c5014,reinterpret_cast<void*>(Close));
    SetImport(0x10c5018,reinterpret_cast<void*>(Open));
    SetImport(0x10c501c,reinterpret_cast<void*>(Read));
    HookJump(0xf05a6b,reinterpret_cast<void*>(&_stricmp));
    HookJump(0xb7d2b0,reinterpret_cast<void*>(Log));
    CheckBuffer();
}
static U Get(const char* p,void* data,U n) { return Call(0x4cf3d0,{},{P(p),P(data),n}); }
static bool Set(const char* p,const void* data,U n,U t) {
    return Call(0x4ce4f0,{},{P(p),P(data),n,t})&255;
}
static bool Dword(const char* p,U n) { return Call(0x4cf600,{0,P(p)},{n})&255; }
static bool String(const char* p,const char* s) { return Call(0x4cf620,{0,0,0,0,P(s)},{P(p)})&255; }
}
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    regtest::Setup();
    regtest::Run(argc>1 ? std::atoi(argv[1]) : 486);
}
