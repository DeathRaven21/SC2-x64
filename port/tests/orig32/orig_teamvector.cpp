#include "vector_length.h"
#include "vector_unwind.h"
#include "../teamvector_fixture.h"

namespace teamvector {
using vector32::Read;
static U armies[7]{};
template<bool Alert> struct Original {
    static constexpr U width=Alert?32:16;
    U v[4]{};
    U Size() const { return (v[2]-v[1])/width; }
    U At(U i) const { return v[1]+i*width; }
    Original(U n,U seed) {
        Resize(n);
        // The alert resize helper does not initialize its added values.
        // Write all fields before making any observation.
        for (U i=0;i<n;++i) {
            U s=seed+3*i;
            auto* row=reinterpret_cast<U*>(At(i));
            if constexpr (Alert) {
                row[0]=Value(s,0);
                for (U j:{1,2,3,5,6}) row[j]=Float(s,j);
                row[4]=Value(s,4);row[7]=s&1;
            } else {
                row[0]=s%8?P(armies+s%8-1):0;
                row[1]=Value(s,1)&65535;
                row[2]=Float(s,2);row[3]=Float(s,3);
            }
        }
    }
    Original(const Original& other) {
        Check(Call(Alert?0x977e20:0x97a0a0,{0,P(other.v)},{P(v)})==P(v));
    }
    void Assign(const Original& other) {
        if constexpr (Alert) Check(Call(0x97a260,{P(v)},{P(other.v)})==P(v));
        else Check(Call(0x97a140,{P(v),0,0,0,P(other.v)})==P(v));
    }
    void Reserve(U n) { Call(Alert?0x9791f0:0x978d40,{0,P(v)},{n}); }
    void Insert(U at,U count,U src) {
        Call(Alert?0x979350:0x978ec0,{0,count},{P(v),At(at),At(src)});
    }
    void Append(U src) {
        if constexpr (Alert) Call(0x977ec0,{0,At(src),0,0,0,P(v)});
        else Call(0x977d80,{0,0,At(src),0,0,P(v)});
    }
    void Resize(U n) {
        if constexpr (Alert) Call(0x978690,{0,n,P(v)});
        else Call(0x978480,{P(v),n});
        Check(Size()==n);
    }
    void Trace() const {
        Show(Size());Show((v[3]-v[1])/width);
        for (U i=0;i<Size();++i) {
            auto* row=reinterpret_cast<const U*>(At(i));
            if constexpr (Alert) sticmd::Raw(row,32);
            else {
                Show(row[0]?(row[0]-P(armies))/4+1:0);
                Show(row[1]&65535);Show(row[2]);Show(row[3]);
            }
        }
    }
    ~Original() {
        // Both release the team's +0x28 vector, including its unwind path.
        auto release=Alert ? (Size()%2 ? 0x968f70:0x967c70):0x9785c0;
        Call(release,{0,0,0,0,P(v)});
        Check(!v[1] && !v[2] && !v[3]);
    }
    static void Limits() {
        if constexpr (Alert) {
            vector32::Cleanup(0x977e20,{0x977ea0});
            vector32::Cleanup(0x9791f0,{0x9792bf});
            vector32::Cleanup(0x979350,{0x9794a4,0x9794b0});
        } else {
            vector32::Cleanup(0x97a0a0,{0x97a120});
            vector32::Cleanup(0x978d40,{0x978e0f});
            vector32::Cleanup(0x978ec0,{0x979027,0x979033});
        }
        vector32::captured=false;
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureAlignedThrow));
        Call(Alert?0x979570:0x979120);
        Check(vector32::captured);
    }
};
} // namespace teamvector

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return teamvector::Cases<teamvector::Original>(argc,argv);
}
