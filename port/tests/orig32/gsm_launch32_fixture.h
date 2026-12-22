#pragma once
#include "vfs.h"
#include "gsm_game.h"
#include "gsm_peers.h"
#include "script_state.h"
#include "client32.h"
#include "../gsmsession_fixture.h"

namespace gsmsession {
using bvser32::Word;
static Byte& B(U p) { return clients::Byte(p); }
using clients::String;
static U current;
static void __cdecl Log(const char*,...) {}
static void __cdecl Started() {
    Check(Word(0x18f069c)!=0);
    std::printf(" event%d",int(Word(current+0x29c)));
}
static void Assign(U p,const std::string& s) {
    Call(0x405770,{0,p},{P(s.c_str()),U(s.size())});
}
static void ReadLaunch(U launch,U s) {
    Check(Word(launch+0x2c)==s);
    U info=Word(launch+0x1c);
    Launch(B(launch+0x24),B(launch+0x25),B(launch+0x26),Word(launch+0x30),
           String(launch),int(Word(info+0x68)),B(info+0x88),Word(info+0xb0));
    for (U p=Word(info+0x58);p<Word(info+0x5c);p+=36)
        std::printf(" s%u.%u[%s]",Word(p),Word(p+32),String(p+4));
    for (U a=Word(info+0x48);a<Word(info+0x4c);a+=32) {
        std::printf(" a%u",Call(0x4012e0,{},{a}));
        auto next=[&](U pos){ return Call(0x401460,{pos,0,0,0,0,a}); };
        for (U pos=next(~0u),left=Call(0x4012e0,{},{a});left;--left,pos=next(pos)) std::printf(".%u",pos);
    }
    U m=Word(launch+0x28),n=Call(0x5db790,{0,m});
    std::printf(" n%u",n);
    for (U i=0;i<n;++i) {
        auto p=Call(0x5db7a0,{0,m},{i});
        if (p) std::printf(" c%u.%u.%u[%s]",Word(p+0x20),Word(p+0x24),Word(p+0x50),String(p+4));
        else std::printf(" -");
    }
    int count=int((Word(info+0x4c)-Word(info+0x48))/32);
    for (int i=-1;i<=count;++i) {
        std::printf(" r");
        for (int j=0;j<5;++j) std::printf(".%u",Call(0xad8520,{0,U(i),s}));
    }
    auto bytes=[](U p){ Bytes(std::string(String(p),Word(p+20))); };
    bytes(info+0x28);
    bytes(info+0xc);
    for (U p=Word(info+0xa4);p<Word(info+0xa8);p+=28) bytes(p);
}
// The original dispatcher registers ranges on the embedded receiver links.
// Disconnected peers live until their dispatchers have released those links.
constexpr U link=0x18f2060;
struct Peer {
    U object[259]{},id=0;
    U methods[9]{0,0,P((void*)Delay),P((void*)Delay),P((void*)Send),0,0,P((void*)Disconnect),0};
    static float __thiscall Delay(U) { return 0; }
    static void __thiscall Send(U c,U m) {
        std::printf(" send%u.%u",Word(c+259*4),Word(m+4)-Word(m));
    }
    static void __thiscall Disconnect(U c) { std::printf(" disconnect%u",Word(c+259*4)); }
    void Start(U who) {
        id=who;
        object[0]=P(methods);
        Call(0x4a4220,{0,0,P(object+1)});
        U pair[]={id,P(object)},out[2]{};
        Check(Call(0xaf14b0,{link+0x48},{P(out),P(pair)})==P(out) && (out[1]&255));
        Call(0x4a4330,{P(object+1)},{110,120,link});
        Call(0x4a4330,{P(object+1)},{130,200,link});
    }
    ~Peer() { if (id) Call(0x4a4260,{0,0,0,0,P(object+1)}); }
};
} // namespace gsmsession
