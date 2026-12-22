#include "bvser.h"
#include "../steamrating_fixture.h"

namespace steamrating {
struct Original {
    struct { float value; int count; } mean{3.5f,5};
    Original() { Call(0xb05290,{P(&mean)}); }
    void Pair(float& a,float& b,bool won) {
        Call(0xb051f0,{0,0,0,0,P(&b),P(&a)},{U(won)});
    }
    void Add(float v) { Call(0xb052a0,{P(&mean)},{Bits(v)}); }
    float Mean() const { return mean.value; }
    int Count() const { return mean.count; }
};
} // namespace steamrating
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return steamrating::Run<steamrating::Original>(argc,argv);
}
