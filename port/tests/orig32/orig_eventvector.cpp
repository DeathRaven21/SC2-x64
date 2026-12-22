#include "vector_length.h"
#include "vector_unwind.h"
#include "../eventvector_fixture.h"

namespace eventvector {
using vector32::Read;
static U targets[7];
template<Link L> struct Original {
    static constexpr U Address(U event,U response,U platoon,U item) {
        switch (L) {
        case Link::Event: return event;
        case Link::Response: return response;
        case Link::Platoon: return platoon;
        case Link::Item: return item;
        }
        std::abort();
    }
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
        Check(Call(Address(0x938da0,0x93bc50,0x945020,0x951600),{},{P(vec),P(other.vec)})==P(vec));
        if (Size()) {
            Check(vec[1]!=other.vec[1]);
            if constexpr (L==Link::Event) {
                U copy[4]{};
                Check(Size()<=4);
                Check(Call(0x93d880,{},{vec[1],vec[2],P(copy)})==P(copy+Size()));
                for (U i=0;i<Size();++i) Check(copy[i]==Read(At(i)));
            }
        }
    }
    void Reserve(U n) {
        Call(Address(0x938e60,0x938970,0x942a10,0x950170),{0,P(vec)},{n});
    }
    void Insert(U index,U count,U source) {
        Call(Address(0x939010,0x938af0,0x943310,0x9502f0),{count},{P(vec),At(index),At(source)});
    }
    void Assign(const Original& other) {
        Check(Call(Address(0x936940,0x93bd10,0x9450e0,0x9516c0),{},{P(vec),P(other.vec)})==P(vec));
    }
    void Swap(Original& other,U i) {
        static constexpr U f[]{0x943c50,0x943d20,0x943db0,0x9443d0,0x944420,0x944470,0x9446f0};
        if (i==6) Call(f[i],{0,P(vec),P(other.vec)});
        else Call(f[i],{P(vec),0,P(other.vec)});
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
        U cleanup=Size() ? Address(0x937a30,0x937840,0x9432e0,0x94fde0)
                         : Address(0x936910,0x936800,0x9429e0,0x94f7c0);
        Call(cleanup,{0,0,0,0,P(vec)});
        Check(!vec[1] && !vec[2] && !vec[3]);
    }
    static void Limits() {
        if constexpr (L==Link::Item) {
            vector32::Cleanup(0x950170,{0x95023b});
            vector32::Cleanup(0x951600,{0x9516a9});
        } else if constexpr (L==Link::Platoon) {
            vector32::Cleanup(0x942a10,{0x942adb});
            vector32::Cleanup(0x945020,{0x9450c9});
        } else if constexpr (L==Link::Response) {
            vector32::Cleanup(0x938970,{0x938a3b});
            vector32::Cleanup(0x93bc50,{0x93bcf9});
        } else {
            vector32::Cleanup(0x938da0,{0x938e49});
            vector32::Cleanup(0x938e60,{0x938f2b});
        }
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(Address(0x9391f0,0x938cd0,0x943520,0x9504d0));
        Check(vector32::captured);
    }
};
} // namespace eventvector

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return eventvector::Cases<eventvector::Original>(argc,argv);
}
