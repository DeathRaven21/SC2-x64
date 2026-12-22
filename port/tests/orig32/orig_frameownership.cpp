#include "orig32.h"
#include "../frameownership_fixture.h"

namespace frameownership {
struct Block {
    U methods,refs=1,weak=1;
    Trace log;
    static void __thiscall Dispose(Block* b) { ++b->log.disposed; }
    static void __thiscall Free(Block* b) { ++b->log.freed; }
    Block() {
        static U table[]={0,U(&Dispose),U(&Free)};
        methods=P(table);
    }
};
struct Shared { U ptr,owner; };
struct Original {
    static void Compare(U a,U b,U i) {
        U x[]={a,i},y[]={b,i%2 ? i:i+1};
        std::printf("%u",Call(0x870dd0,{0,P(x)},{P(y)})&255);
        Check(Call(0x870fd0,{i})==i);
    }
    static void Owners(U i,U mode) {
        Block a,b;
        a.weak+=i&1;
        b.weak+=i>>1&1;
        Shared source{(i&4) ? 0:P(&a), (i&8) ? 0:P(&a)};
        Shared target{(i&16) ? 0:P(&b), (i&32) ? 0:P(&b)};
        if (!source.owner) a.refs=0;
        if (!target.owner) b.refs=0;
        if (i&64) { source.owner=target.owner; b.refs*=2; a.refs=0; }
        Shared copy{};
        Call(0x8736f0,{P(&copy),P(&source)});
        Check(copy.ptr==source.ptr && copy.owner==source.owner);
        if (i&128) source.ptr=P(&i);
        auto trace=[&] { a.log.Print(a.refs); b.log.Print(b.refs); };
        trace();
        auto& src=(i&256) ? target:source;
        Check(Call(0x87b6c0,{P(&src),0,0,0,P(&target)})==P(&target));
        Check(target.ptr==src.ptr && target.owner==src.owner);
        trace();
        constexpr U fn[]={0x870ee0,0x870f20,0x870f60,0x871e10,0x8746a0,0x8746e0,0x87f7d0};
        for (auto* p:{&copy,&source,&target}) {
            Call(fn[mode],{P(p)});
            if (mode==6) Check(!p->ptr && !p->owner);
            trace();
        }
    }
    static void Unlink(U n,U index,U mode) {
        U ring[8][2]{};
        for (U j=0;j<n;++j) {
            ring[j][0]=P(ring[(j+n-1)%n]);
            ring[j][1]=P(ring[(j+1)%n]);
        }
        for (int pass=0;pass<2;++pass) {
            Call(mode ? 0x874720:0x874740,{P(ring[index%n])});
            for (U j=0;j<n;++j) for (U p:ring[j]) std::printf("%u",(p-P(ring))/8);
        }
    }
};
} // namespace frameownership
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return frameownership::Cases<frameownership::Original>(argc,argv);
}
