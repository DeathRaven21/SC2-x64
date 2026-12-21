#include "recon_db.h"
#include "../reconfwd_fixture.h"

namespace reconfwd {
using namespace bvser32;
static bool extraFlags;
struct Original {
    U sim[0xb8/4]{};
    alignas(8) U blips[3][0x768/4]{},maps[2][12]{};
    static void Register() {
        recondb32::Register();
        extraFlags=!Lookup(0x153ee18);
        if (extraFlags) Call(0x106bf50);
        Call(0x106f170);
        Call(0xb661b0);
    }
    static void Finish() {
        Call(0x10a67c0);
        if (extraFlags) Call(0x10a45a0);
        recondb32::Finish();
    }
    Original() {
        for (auto& b:blips) b[0]=0x136715c;
        Call(0xb7f3f0,{P(sim)+0x58});
    }
    void CheckRefs(U i) {
        U flags=i&127,info[13]{};
        auto check=[](U fn,U p,U descriptor) {
            U ref[2]{};
            Require(Call(fn,{p,0,0,0,P(ref)})==P(ref));
            Require(ref[0]==p && ref[1] && ref[1]==Lookup(descriptor));
        };
        check(0x686280,P(blips[i%3]),0x1544cf8);
        check(0x686480,P(&flags),0x153ee18);
        check(0x686e40,P(info),0x1544cd0);
    }
    void Sync(U which,U v) {
        U f[]{0x686940,0x686960,0x686be0};
        Call(f[which],{P(&v),P(sim)});
    }
    void ShowSync() {
        auto* x=sim+0x58/4;
        auto* bytes=reinterpret_cast<unsigned char*>(x+4);
        std::printf(" %u",x[20]);
        for (U j=0;j<4;++j) std::printf(":%x",x[j]);
        for (U j=0;j<x[20];++j) std::printf("%02x",bytes[j]);
    }
    void Bind(U a,bool read) {
        auto bind=[&](U p,U t) {
            U ref[]{p,Lookup(t)};
            Require(ref[1]);
            if (read) Call(0xb668c0,{0,0,0,0,0,a},{P(ref)});
            else Call(0xb67050,{P(ref),0,0,0,0,a});
        };
        for (auto& b:blips) bind(P(b),0x1544cf8);
        for (auto& m:maps) bind(P(m),0x1544f00);
    }
    U B(U i,U j) { U k=Blip(i,j);return k?P(blips[k-1]):0; }
    U M(U i,U j) { U k=Map(i,j);return k?P(maps[k-1]):0; }
    void Write(FILE* f,U i) {
        CheckTypes(*this,i);
        Writer a(f);
        Bind(P(&a),false);
        for (U j=0;j<pairs;++j) {
            U owner[2]{};
            Require(Call(0x689990,{P(owner),B(i,j)},{P(&a)})==P(&a));
            Require(Call(0x68b5b0,{0,M(i,j)},{P(&a)})==P(&a));
        }
    }
    void Read(FILE* f,U i) {
        Reader a(f);
        Bind(P(&a),true);
        for (U j=0;j<pairs;++j) {
            U b=P(blips),m=P(maps),owner[2]{};
            Require(Call(0x687040,{P(owner),P(&a),0,0,0,P(&b)})==P(&a));
            Require(Call(0x68ad00,{P(owner),P(&a),0,0,0,P(&m)})==P(&a));
            Require(b==B(i,j) && m==M(i,j));
        }
    }
};
} // namespace reconfwd

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    script32::Runtime runtime;
    return simarmy::Cases<reconfwd::Original>(argc>1?std::atoi(argv[1]):512,"reconfwd32.tmp");
}
