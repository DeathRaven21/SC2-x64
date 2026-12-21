#include "orig32.h"
#include "ref_view.h"
#include "../sca_fixture.h"

namespace scatest {
extern "C" __attribute__((used)) U __cdecl ScaCopy(U out,const char*) {
    return Call(0xb5abb0,{0,U(file.size())},{out,P(file.data())});
}
static __attribute__((naked)) void CopyView() {
    asm volatile("pushl 4(%esp)\n\tpushl %esi\n\tcall _ScaCopy\n\taddl $8,%esp\n\tret");
}

struct Original {
    U clip[0x34/4]{};
    Original() { HookJump(0x475220,reinterpret_cast<void*>(CopyView)); }
    bool Load(const std::string& path) {
        Check(Call(0x5d9dd0,{P(clip)})==P(clip));
        if (!(Call(0x5d9e90,{0,0,0,0,0,P(clip)},{P(path.c_str())})&255)) {
            Call(0x5d9e00,{},{P(clip)});
            return false;
        }
        Check(clip[9]==clip[11] && clip[12]==clip[11]+Word(Bytes()+28));
        if (Word(file.data()+4)<5) {
            U q[4];
            std::memcpy(q,file.data()+Word(file.data()+28)+12,16);
            Call(0x5da050,{P(q)});
            Check(!std::memcmp(q,Bytes()+Word(Bytes()+28)+12,16));
        }
        Check(path==reftest::Data(*reinterpret_cast<reftest::Text*>(clip)));
        return true;
    }
    const char* Bytes() { return reinterpret_cast<const char*>(clip[9]); }
    size_t Size() { return clip[10]-clip[9]; }
    const char* Name(U i) {
        auto* p=Bytes()+Word(Bytes()+20);
        while (i--) p+=std::strlen(p)+1;
        return p;
    }
    int Parent(U i) { return int(Word(Bytes()+Word(Bytes()+24)+4*i)); }
    void Root(Digest& d) { d.Add(reinterpret_cast<const void*>(clip[12]),28); }
    void Dense(Digest& d,U frame,U bone) {
        auto stride=8+28*Word(Bytes()+16);
        d.Add(reinterpret_cast<const void*>(clip[12]+28+stride*frame+8+28*bone),28);
    }
    void Keys(Digest& d,int bone,float time,const char* keys,U n) {
        Check(!(time>floats::FromBits(Word(keys+32*(n-1)))));
        U left=0,right=0,t=floats::Bits(time);
        Call(0x5da180,{U(bone),P(clip)},{t,P(&left),P(&right)});
        Check(left>=P(keys) && left+32==right && right<P(keys)+32*n);
        Check(Call(0x5da080,{U(bone),P(clip)},{t})==left);
        Check(Call(0x5da130,{P(clip),U(bone)},{t})==right);
        d.Add(reinterpret_cast<const void*>(left),64);
    }
    void Invalid() {} // No original queries against an invalid track span.
    void Drop() { Call(0x5d9e00,{},{P(clip)}); }
};
} // namespace scatest
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return scatest::Cases<scatest::Original>(argc,argv);
}
