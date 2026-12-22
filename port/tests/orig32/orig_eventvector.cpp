#include "vector_length.h"
#include "vector_unwind.h"
#include "../eventvector_fixture.h"

namespace eventvector {
using vector32::Read;
static U targets[7];
template<bool Response> struct Original {
    U vec[4]{};
    U At(U i) const { return vec[1]+4*i; }
    U Size() const { return (vec[2]-vec[1])/4; }
    Original(U n,U seed) {
        Reserve(n);
        for (U i=0;i<n;++i) {
            U j=(seed+3*i)%8;
            *reinterpret_cast<U*>(At(i))=j ? P(targets+j-1):0;
        }
        vec[2]=At(n);
    }
    Original(const Original& other) {
        Check(Call(Response?0x93bc50:0x938da0,{},{P(vec),P(other.vec)})==P(vec));
        if (Size()) {
            Check(vec[1]!=other.vec[1]);
            if constexpr (!Response) {
                U copy[4]{};
                Check(Size()<=4);
                Check(Call(0x93d880,{},{vec[1],vec[2],P(copy)})==P(copy+Size()));
                for (U i=0;i<Size();++i) Check(copy[i]==Read(At(i)));
            }
        }
    }
    void Reserve(U n) {
        Call(Response?0x938970:0x938e60,{0,P(vec)},{n});
    }
    void Insert(U index,U count,U source) {
        Call(Response?0x938af0:0x939010,{count},{P(vec),At(index),At(source)});
    }
    void Assign(const Original& other) {
        Check(Call(Response?0x93bd10:0x936940,{},{P(vec),P(other.vec)})==P(vec));
    }
    void Trace() const {
        Show(Size());Show((vec[3]-vec[1])/4);
        for (U i=0;i<Size();++i) {
            U p=Read(At(i));
            Check(!p || (p>=P(targets) && p<P(targets+7)));
            Show(p?(p-P(targets))/4+1:0);
        }
    }
    ~Original() {
        U cleanup=Size()? (Response?0x937840:0x937a30) : (Response?0x936800:0x936910);
        Call(cleanup,{0,0,0,0,P(vec)});
        Check(!vec[1] && !vec[2] && !vec[3]);
    }
    static void Limits() {
        if constexpr (Response) {
            vector32::Cleanup(0x938970,{0x938a3b});
            vector32::Cleanup(0x93bc50,{0x93bcf9});
        } else {
            vector32::Cleanup(0x938da0,{0x938e49});
            vector32::Cleanup(0x938e60,{0x938f2b});
        }
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(Response?0x938cd0:0x9391f0);
        Check(vector32::captured);
    }
};
} // namespace eventvector

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return eventvector::Cases<eventvector::Original>(argc,argv);
}
