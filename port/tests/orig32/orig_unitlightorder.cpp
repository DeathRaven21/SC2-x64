#include "bvser.h"
#include "vector_length.h"
#include "vector_unwind.h"
#include "../unitlightorder_fixture.h"

namespace lightorder {
using vector32::Read;
struct Original {
    U lights[122][16]{},visible[4]{},ranked[4]{};
    ~Original() {
        if (visible[1]) Call(0xbbc8a0,{},{visible[1]});
        Call(0x9d56a0,{0,0,0,0,P(ranked)});
        Check(!ranked[1] && !ranked[2] && !ranked[3]);
    }
    void Insert(U i,U at,float radius,float distance,float alignment) {
        lights[i][0x34/4]=Bits(radius);
        U item[]={P(lights[i]),Bits(distance),Bits(alignment)};
        Call(0x9d6220,{i && i%7==2?visible[1]+4*(i/2):P(item)},{P(visible),visible[1]+4*at});
        if (i%4==1 || i%3==0) {
            U out=0;
            Call(0x9d5bc0,{0,0,0,0,0,P(ranked)},{P(&out),ranked[1]+at*12,
                 i%4==1?ranked[1]+12*(i/2):P(item)});
            Check(out==ranked[1]+at*12);
        } else Call(0x9d56f0,{P(ranked)},{P(item)});
        Show((visible[3]-visible[1])/4); Show((ranked[3]-ranked[1])/12);
    }
    void Snapshot() const {
        for (U p=visible[1];p!=visible[2];p+=4) Show((Read(p)-P(lights))/sizeof lights[0]);
        for (U p=ranked[1];p!=ranked[2];p+=12) {
            Show((Read(p)-P(lights))/sizeof lights[0]); Show(Read(p+4)); Show(Read(p+8));
        }
    }
    void Heap() { Call(0x9d8c80,{},{ranked[1],ranked[2],0}); }
    void Drain() { Call(0x9d90b0,{},{ranked[1],ranked[2],0}); }
    void Sort(U budget) { Call(0x9d8270,{},{ranked[1],ranked[2],budget,0}); }
    static void Limits() {
        vector32::Cleanup(0x9d6400,{0x9d6587,0x9d6593});
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        for (U addr:{0x9d6670u,0x9d7370u}) {
            vector32::captured=false;
            Call(addr);
            Check(vector32::captured);
        }
    }
};
} // namespace lightorder

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    return lightorder::Cases<lightorder::Original>(argc,argv);
}