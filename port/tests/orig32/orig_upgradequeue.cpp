#include "vector_length.h"
#include "vector_unwind.h"
#include "../upgradequeue_fixture.h"

namespace upgradequeue {
struct Pair { U from,to; };
struct Original {
    U before[0xa28/4]{};
    stats32::Vector<Pair> v{};
    U after=0x1badface;
    explicit Original(U reserve) {
        Check(P(&v)==P(this)+0xa28);
        if (reserve) {
            v.begin=v.end=reinterpret_cast<Pair*>(Call(0x7d9900,{0,reserve}));
            v.cap=v.begin+reserve;
        }
    }
    ~Original() {
        Check(!before[0xa24/4] && after==0x1badface);
        if (v.begin) Call(0xbbc8a0,{},{P(v.begin)});
    }
    U Capacity() { return Call(0x7d9850,{P(&v)}); }
    void Clear() { v.end=v.begin; }
    void Push(bool append,U n,U at,U source,U from,U to) {
        Pair one{};
        Check(Call(0x7d9830,{P(&one)},{from,to})==P(&one));
        const Pair& value=source<n ? v.begin[source]:one;
        if (append) Call(0x7d9f80,{P(this),0,P(&value)});
        else {
            U result=0;
            Check(Call(0x7d9eb0,{0,0,P(&value),0,0,P(&v)},{P(&result),P(v.begin)+8*at})==P(&result));
            Check(result==P(v.begin+at));
        }
        Check(Call(0x7d9970,{0,P(&v)})==n+1);
    }
    void Show(U n) {
        Check(v.end==v.begin+n);
        for (auto* it=v.begin;it!=v.end;++it) Emit(it->from,it->to);
        std::putchar('|');
    }
    static void Finish() {
        Check(Call(0x7d98e0)==0x1fffffffu && Call(0x7d98f0)==0x1fffffffu);
        vector32::Cleanup(0x7d9c50,{0x7d9d9e,0x7d9daa});
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x7d9870);
        Check(vector32::captured);
    }
};
} // namespace upgradequeue
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return upgradequeue::Run<upgradequeue::Original>(argc,argv);
}
