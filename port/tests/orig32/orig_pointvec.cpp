#include "vector_length.h"
#include "vector_unwind.h"
#include "../pointvec_fixture.h"

namespace pointvec {
struct Original {
    U v[4]{};
    explicit Original(U count,Point p) {
        Call(0xa0f6f0,{0,count},{P(v),P(&p)});
    }
    ~Original() {
        Call(0x8dc790,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    U Size() const { return (v[2]-v[1])/8; }
    U At(U n) const { return v[1]+8*n; }
    void Set(U i,Point p) { std::memcpy(reinterpret_cast<void*>(At(i)),&p,sizeof(p)); }
    void Shrink(U n) { Call(0xa0f400,{0,n,P(v)}); }
    void Insert(U i,U count,Point p,bool alias) {
        Call(0x8dc9d0,{0,count,P(v)},{At(i),alias ? At(Size()-1):P(&p)});
    }
    void Resize(U n,Point p) { Call(0xa0f7a0,{0,n,P(v)},{p.x,p.y}); }
    void Erase(U first,U last) {
        U next=0;
        Call(0xa0fd00,{P(&next),0,0,0,0,P(v)},{At(first),At(last)});
        Check(next==At(first));
    }
    void Assign(Original& src) { Check(Call(0xa0f310,{P(v)},{P(src.v)})==P(v)); }
    void Dump() const {
        Show(Size());Show((v[3]-v[1])/8);
        for (U p=v[1];p!=v[2];p+=4) Show(vector32::Read(p));
    }
    static void Limits() {
        vector32::Cleanup(0x8dc9d0,{0x8dcb2e,0x8dcb3a});
        vector32::Cleanup(0xa0f6f0,{0xa0f789});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x8dcc20);
        Check(vector32::captured);
    }
};
} // namespace pointvec
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return pointvec::Cases<pointvec::Original>(argc,argv);
}
