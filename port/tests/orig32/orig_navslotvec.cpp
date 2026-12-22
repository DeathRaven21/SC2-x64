#include "vector_length.h"
#include "vector_unwind.h"
#include "../navslotvec_fixture.h"

namespace navslotvec {
struct Original {
    U holder[5]{},*v=holder+1;
    Original() { Call(0xb40660,{P(v)}); }
    void Clear() {
        Call(0xb40670,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    ~Original() { Clear(); }
    void Copy(const Trial& d) {
        Call(0xb405e0,{P(holder)});
        Check(v[2]-v[1]==64 && !vector32::Read(v[1]+56) && !vector32::Read(v[1]+60));
        Clear();
        Row copy{};
        for (U f:{0xb413f0u,0xb41510u,0xb41530u,0xb415c0u}) {
            copy.flags=0xa800;
            if (f==0xb413f0)
                Check(Call(f,{P(&copy),P(d.src)},{P(d.src+1)})==P(&copy)+64);
            else Call(f,{P(d.src),0,0,0,0,P(&copy)});
            Show(copy,true);
            Check(copy.next==d.src[0].next && copy.prev==d.src[0].prev);
        }
    }
    void Insert(const Trial& d) {
        U cap=d.n+d.spare;
        if (cap) {
            v[1]=Call(0xb41360,{0,cap});
            v[2]=v[1]+64*d.n;v[3]=v[1]+64*cap;
            std::memcpy(reinterpret_cast<void*>(v[1]),d.src,64*d.n);
        }
        Call(0xb40e10,{0,d.alias<d.n?v[1]+64*d.alias:P(d.src+d.n)},{P(v),v[1]+64*d.at});
        Out((v[2]-v[1])/64);Out(Call(0xb411f0,{P(v)}));
        for (U p=v[1];p<v[2];p+=64) {
            Row r;
            std::memcpy(&r,reinterpret_cast<void*>(p),sizeof(r));
            Check(r.next==(r.id^0x5599) && r.prev==(r.id^0xaa77));
            Show(r,d.spare && p<v[2]-64);
        }
    }
    static void Limits() {
        Check(Call(0xb41250)==0x3ffffff);
        vector32::Cleanup(0xb40e10,{0xb40f5b,0xb40f67});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0xb41030);
        Check(vector32::captured);
    }
};
} // namespace navslotvec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return navslotvec::Run<navslotvec::Original>(argc,argv);
}
