#include "vector_length.h"
#include "vector_unwind.h"
#include "../weakqueues_fixture.h"

namespace weakqueues {
using vector32::Read;
template<bool Platoon> struct Original {
    U heads[4]{},v[5][4]{};
    U At(U k,U i) const { return v[k][1]+8*i; }
    U Size(U k) const { return (v[k][2]-v[k][1])/8; }
    void Resize(U k,U n) {
        Call(Platoon?0x940a80:0x940730,{0,n,P(v[k])});
        Check(Size(k)==n);
    }
    void Set(U k,U at,U target) {
        U* p=reinterpret_cast<U*>(At(k,at));
        Check(!p[0]);
        if (target) {
            p[0]=P(heads+target-1);
            p[1]=heads[target-1];
            heads[target-1]=P(p);
        }
    }
    void Reserve(U k,U n) { Call(Platoon?0x9422a0:0x941750,{0,P(v[k])},{n}); }
    void Insert(U k,U at,U count,U source) {
        Call(Platoon?0x942440:0x9418f0,{},{P(v[k]),At(k,at),count,At(k,source)});
    }
    void Erase(U k,U first,U last) {
        U next=0;
        Check(Call(Platoon?0x943100:0x943020,{0,0,0,0,0,P(v[k])},{P(&next),At(k,first),At(k,last)})==P(&next));
        Check(next==At(k,first));
    }
    void Copy(U dst,U src) {
        Check(Call(Platoon?0x944e30:0x944a20,{},{P(v[dst]),P(v[src])})==P(v[dst]));
        if constexpr (Platoon) {
            U slots[8]{};
            Check(Size(src)<=4);
            U last=P(slots)+8*Size(src);
            Check(Call(0x946850,{},{At(src,0),v[src][2],P(slots)})==last);
            for (U i=0;i<Size(src);++i) Check(slots[2*i]==Read(At(src,i)));
            Call(0x945b40,{0,P(slots),last},{0});
        }
    }
    void Assign(U dst,U src) {
        Check(Call(Platoon?0x944ef0:0x944ae0,{P(v[dst])},{P(v[src])})==P(v[dst]));
    }
    U Label(U p) const {
        for (U k=0;k<5;++k)
            for (U i=0;i<Size(k);++i)
                if (p==At(k,i)) return 1+i+64*k;
        std::abort();
    }
    void Trace() const {
        for (U k=0;k<5;++k) {
            Show(Size(k));Show((v[k][3]-v[k][1])/8);
            for (U i=0;i<Size(k);++i) {
                auto p=Read(At(k,i));
                Show(p?(p-P(heads))/4+1:0);
            }
        }
        for (U p:heads) {
            U n=0;
            for (;p;p=Read(p+4)) {
                Check(++n<128);
                Show(Label(p));
            }
            Show(0);
        }
    }
    void Clear() {
        for (U k=0;k<5;++k) {
            Call(Platoon?0x940b50:k%2?0x9407f0:0x93f6c0,{0,0,0,0,P(v[k])});
            Check(!v[k][1] && !v[k][2] && !v[k][3]);
        }
        for (U p:heads) Check(!p);
    }
    static void Limits() {
        if constexpr (Platoon) {
            vector32::Cleanup(0x9422a0,{0x942379});
            vector32::Cleanup(0x942440,{0x9425b1,0x94267b});
            vector32::Cleanup(0x944e30,{0x944ed9});
        } else {
            vector32::Cleanup(0x941750,{0x941829});
            vector32::Cleanup(0x9418f0,{0x941a61,0x941b2b});
            vector32::Cleanup(0x944a20,{0x944ac9});
        }
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(Platoon?0x942730:0x941be0);
        Check(vector32::captured);
    }
};
} // namespace weakqueues

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return weakqueues::Cases<weakqueues::Original>(argc,argv);
}
