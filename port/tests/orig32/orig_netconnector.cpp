#include "bvser.h"

namespace {
using namespace bvser32;

void RegisterProtocol() {
    Redirect();
    for (U flags:{0u,1u}) {
        U t=P(std::calloc(1,0x78));
        Call(0x41f430,{},{t});
        Call(0x4a7000,{},{t});
        if (Call(0x4a6fd0,{0,t},{flags})!=t) std::abort();
        if (!flags) std::free(reinterpret_cast<void*>(t));
    }
    Call(0x4a6f40);
    U t=Lookup(0x152e540);
    U name=Call(Slot(t,3),{0,t});
    if (Call(Slot(t,8),{0,t})!=t || Call(0xb5c9c0,{},{name})!=t) std::abort();
    std::printf("%s %d %s",reinterpret_cast<const char*>(name),Word(t+8),
                reinterpret_cast<const char*>(Word(t+0x64)));
    for (U p=Word(t+0x6c);p!=Word(t+0x70);p+=8)
        std::printf(" %s=%d",reinterpret_cast<const char*>(Word(p+4)),int(Word(p)));
    std::putchar('\n');
}

// Hook every transport factory before the first factory call. The x86
// factory carries its host-order port in DI and the UDP weak ref on stack.
U which,seenPort,seenProvider,instance,allocation;
void* __cdecl Allocate(size_t n) {
    if (n!=12 || allocation) std::abort();
    void* p=std::malloc(n);
    allocation=P(p);
    return p;
}
U __cdecl TCP() {
    unsigned reg;
    asm volatile("movl %%edi,%0":"=r"(reg));
    which=1; seenPort=uint16_t(reg);
    return instance;
}
U __cdecl UDP(U provider) {
    unsigned reg;
    asm volatile("movl %%edi,%0":"=r"(reg));
    which=2; seenPort=uint16_t(reg); seenProvider=provider;
    return instance;
}
U __cdecl Steam() { which=4; return instance; }

void CheckNull() {
    U base=0;
    Call(0x4a6af0,{0,P(&base)});
    if (base!=0x134254c || Call(0x4a6b10,{0,P(&base)},{0})!=P(&base)) std::abort();
    U c=P(std::malloc(12));
    Call(0x4a6da0,{c});
    if (Word(c)!=0x134259c || Word(c+4) || Word(c+8)) std::abort();
    U id[]={0x9abcdef0,0x12345678},address=0x10203040;
    uint16_t port=0xabcd;
    U m[24]{},s[8],weak[2]={1,1};
    for (U& x:s) x=0xdeadbeef;
    auto invoke=[=](U slot,std::initializer_list<U> args={}) {
        return Call(Slot(c,slot),{0,c},args);
    };
    std::printf("null %d %u",invoke(2),invoke(3)&0xffff);
    std::printf(" %d %d",invoke(4,{id[0],id[1]})!=0,invoke(5,{address,port})!=0);
    std::printf(" %d %d",int(invoke(6,{P(id)})&255),int(invoke(7,{P(&address),P(&port)})&255));
    std::printf(" %d %d",invoke(8,{id[0],id[1]})!=0,invoke(9,{address,port})!=0);
    invoke(10,{id[0],id[1]});
    invoke(11,{address,port});
    invoke(12,{P(m),0});
    invoke(13); invoke(14); invoke(15,{P(&port)}); invoke(16);
    if (invoke(17,{P(s),~0u})!=P(s) || s[0]!=0xdeadbeef || s[1] || s[2] || s[3]) std::abort();
    if (invoke(18,{P(weak)})!=P(weak) || weak[0] || weak[1]) std::abort();
    std::printf(" %08x%08x %08x %04x %u %llu %llu %d\n",id[1],id[0],address,unsigned(port),
                s[2]-s[1],(uint64_t(s[5])<<32)+s[4],(uint64_t(s[7])<<32)+s[6],!weak[1]);
    invoke(1);
    HookJump(0x4b24d0,reinterpret_cast<void*>(&TCP));
    HookJump(0x4b92e0,reinterpret_cast<void*>(&UDP));
    HookJump(0x4ae830,reinterpret_cast<void*>(&Steam));
    HookJump(0xefe00e,reinterpret_cast<void*>(&Allocate));
}

void Select(int protocol,uint16_t port,unsigned mode) {
    U provider[2]{},out[2]={1,1},control[]={0,1,2},probe[]={0x134259c,0,0};
    which=seenPort=seenProvider=allocation=0;
    instance=mode?P(probe):0;
    if (mode==2) { probe[1]=instance; probe[2]=P(control); }
    if (Call(0x4a6ce0,{0,P(provider),0xabcd0000u|port},{P(out),U(protocol)})!=P(out)) std::abort();
    if (out[1] && (out[0]!=instance || out[1]!=P(control) || control[2]!=3)) std::abort();
    std::printf("%d %u %u %d %d %u",protocol,which,seenPort,seenProvider==P(provider),
                out[0]!=0,out[1]?control[1]:0);
    control[1]=0;
    std::printf(" %d\n",!out[1] || !control[1]);
    Call(0x4a6cc0,{P(out)});
    if (control[2]!=2) std::abort();
    if (allocation) Call(0x4a6b50,{0,allocation});
    if (instance) Call(0x4a6de0,{},{instance});
    if (control[2]!=(mode==2?1u:2u)) std::abort();
}

#include "../netconnector_script.inc"
}

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    RunConnectors(argc>1?std::atoi(argv[1]):256);
}
