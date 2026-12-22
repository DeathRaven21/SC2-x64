#include "vector_unwind.h"
#include "vector_length.h"
#include "../rangevector_fixture.h"

namespace rangevector {
struct Original {
    U list[4]{};
    ~Original() {
        Call(0x9f31f0,{0,0,0,0,P(list)});
        Check(!list[1] && !list[2] && !list[3]);
    }
    U Capacity() const { return (list[3]-list[1])/16; }
    void Push(const Ring& ring) { Call(0x9f3240,{0,0,P(&ring),0,0,P(list)}); }
    void Insert(U pos,U source) {
        Call(0x9f4d30,{},{P(list),list[1]+pos*16,list[1]+source*16});
    }
    void PrintAll() const {
        Print((list[2]-list[1])/16);
        Print(Capacity());
        for (U p=list[1];p!=list[2];p+=16) Print(*reinterpret_cast<const Ring*>(p));
    }
    void Clear() { Call(0x9f32a0,{0,0,0,0,P(list)}); }
    void NoRush(U state,const Ring& pair,int ticks,float radius) {
        U army[0x1fc/4]{};
        U session[0x4c4/4]{},armies[]{0,P(army)};
        session[0x408/4]=P(armies);
        session[0x4c0/4]=state==0?~0u:state>1;
        U* fields=army+0x1e4/4;
        fields[0]=floats::Bits(pair.x); fields[1]=floats::Bits(pair.z);
        fields[2]=U(ticks); fields[3]=floats::Bits(radius);
        fields[4]=floats::Bits(pair.minimum);fields[5]=floats::Bits(pair.maximum);
        Call(0x9f21c0,{P(list),0,0,0,P(session)});
    }
    static void CheckLimits() {
        vector32::Cleanup(0x9f4d30,{0x9f4e7a,0x9f4e86});
        Check(vector32::Read(0x9f4d72)==0xfffffff);
        HookJump(0xf0dc2a,reinterpret_cast<void*>(vector32::CaptureThrow));
        Call(0x9f4f50);
        Check(vector32::captured);
    }
};
} // namespace rangevector
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return rangevector::Run<rangevector::Original>(argc,argv);
}