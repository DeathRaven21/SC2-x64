#include "net_socket.h"
#include "classic_locale.h"
#include <cstring>
#include <string>

namespace {
using namespace net32;
struct Resolver {
    virtual ~Resolver()=default;
    virtual int Resolve(const char*,const char*,int,int,int,U&,uint16_t&)=0;
    virtual std::string FormatError(int)=0;
};

#include "../netaddress_script.inc"

struct AddrInfo {
    int flags,family,type,protocol,length;
    const char* name;
    SockAddr* address;
    AddrInfo* next;
};
static_assert(sizeof(AddrInfo)==32);
SockAddr endpoint;
AddrInfo resultInfo;
bool pending=false;
int __stdcall Resolve(const char* node,const char* service,const AddrInfo* hints,AddrInfo** out) {
    if (pending || hints->flags || hints->length || hints->name || hints->address || hints->next)
        std::abort();
    U address;
    uint16_t port;
    int result=static_cast<Probe*>(current)->Resolve(node,service,hints->family,hints->type,
                                                    hints->protocol,address,port);
    if (result) return result;
    pending=true;
    endpoint={2,Swap16(port),Swap32(address),{}};
    resultInfo={0,2,hints->type,hints->protocol,16,nullptr,&endpoint,nullptr};
    *out=&resultInfo;
    return 0;
}
void __stdcall Free(AddrInfo* input) {
    if (!pending || input!=&resultInfo) std::abort();
    pending=false;
}
U __stdcall FormatMessageMock(U flags,U source,int id,U language,char* out,U count,U args) {
    if (flags!=0x12ff || source || language!=0x400 || count!=1024 || args) std::abort();
    auto s=static_cast<Probe*>(current)->FormatError(id);
    std::memcpy(out,s.c_str(),s.size()+1);
    return U(s.size());
}

void Probe::Prepare() {
    Redirect(*this);
}
bool Probe::InitProbe() { return (Call(0x4a7830)&255)!=0; }
const char* Probe::ErrorProbe() { return reinterpret_cast<const char*>(Call(0x4a7880)); }
bool Probe::Lookup(const char* name,uint16_t fallback,bool tcp,U& a,uint16_t& p) {
    U ok=Call(0x4a7bd0,{},{P(name),fallback,U(tcp),P(&a),P(&p)});
    if (pending) std::abort();
    return (ok&255)!=0;
}

std::string Format(U address,bool shifted) {
    U text[7]{};
    if (shifted) Call(0x4a7e80,{address,P(text)});
    else Call(0x4a7b30,{0,0,0,0,P(text)},{address});
    const char* value=reinterpret_cast<const char*>(text[6]<16 ? P(text+1) : text[1]);
    std::string s(value,text[5]);
    Call(0x4034a0,{0,P(text)});
    return s;
}
std::string Replace(const char* source,U pos,U count,const char* replacement) {
    U t[7]={0,0,0,0,0,0,15};
    Call(0x405770,{0,P(t)},{P(source),U(std::strlen(source))});
    if (Call(0xa1af30,{0,0,P(replacement)},{P(t),pos,count})!=P(t)) std::abort();
    const char* data=reinterpret_cast<const char*>(t[6]<16 ? P(t+1):t[1]);
    std::string result(data,t[5]);
    Call(0x4034a0,{0,P(t)});
    return result;
}
U Parse(const char* text) {
    U t[7]={0,0,0,0,0,0,15};
    Call(0x405770,{0,P(t)},{P(text),U(std::strlen(text))});
    // Passed by value. The original destroys its copy of the string.
    return Call(0x4a7ed0,{},{t[0],t[1],t[2],t[3],t[4],t[5],t[6]});
}
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;
    SetImport(0x10c59c4,reinterpret_cast<void*>(&Resolve));
    SetImport(0x10c59c8,reinterpret_cast<void*>(&Free));
    SetImport(0x10c5520,reinterpret_cast<void*>(&FormatMessageMock));
    RunAddresses(argc>1?std::atoi(argv[1]):512);
}
