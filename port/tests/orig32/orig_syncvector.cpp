#include "vector_length.h"
#include "vector_unwind.h"
#include "../syncvector_fixture.h"
#include <cstring>

namespace syncvector {
struct Record { U local[4],remote[4],beat,sender; };
static_assert(sizeof(Record)==40);
struct Original {
    U vec[4]{};
    U At(U i) const { return vec[1]+i*40; }
    Original(U n,U cap,U seed) {
        if (cap) Check(Call(0x892ae0,{0,0,0,0,cap,P(vec)})&255);
        for (U i=0;i<n;++i) {
            auto item=Make<Record>(seed+11*i);
            Call(0x87f900,{P(vec),P(&item)});
        }
    }
    Original(const Original& other) {
        Check(Call(0x8885a0,{},{P(vec),P(other.vec)})==P(vec));
    }
    ~Original() {
        Call(0x8718f0,{0,0,0,0,P(vec)});
        Check(!vec[1] && !vec[2] && !vec[3]);
    }
    void Insert(U i,U source) {
        auto extra=Make<Record>(0xface3210u);
        U next=0;
        Check(Call(0x881990,{0,0,0,0,0,P(vec)},{P(&next),At(i),source==~0u ? P(&extra):At(source)})==P(&next));
        Check(next==At(i));
    }
    void Append(U source) { Call(0x87f900,{P(vec),At(source)}); }
    void Assign(const Original& other) {
        Check(Call(0x888650,{},{P(vec),P(other.vec)})==P(vec));
    }
    void Trace() const {
        Show((vec[2]-vec[1])/40);Show((vec[3]-vec[1])/40);
        for (U p=vec[1];p!=vec[2];p+=40) {
            Record record;
            std::memcpy(&record,reinterpret_cast<void*>(p),sizeof record);
            ShowRecord(record);
        }
    }
    static void Limits() {
        vector32::Cleanup(0x883760,{0x8838f4,0x883900});
        vector32::Cleanup(0x8885a0,{0x888635});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x8929f0);
        Check(vector32::captured);
    }
};
} // namespace syncvector

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return syncvector::Cases<syncvector::Original>(argc,argv);
}
