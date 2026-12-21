#include "unit_runtime.h"
#include "../physbody_fixture.h"

namespace physbody {
using bvser32::Word;
struct Original {
    void operator()(const Trial& t) {
        U constants[5]{},body[24]{},pose[7]{},angular[3]{},p[3]{};
        Call(0x785b60,{P(body),P(t.params)},{P(constants)});
        std::printf(" %d",body[0]==P(constants));Dump(body+1,23);
        Call(0x785cd0,{0,0,0,0,0,P(t.pose)},{P(body)});
        Dump(body+11,7);
        Call(0x785d40,{0,0,0,0,0,P(pose)},{P(body)});
        Dump(pose,7);
        std::memcpy(body+21,t.angular,12);
        Call(0x7867d0,{0,0,P(body),0,P(angular)});
        Dump(angular,3);
        unit32::Unit unit;
        U motion[0x140/4]{},u=unit.Obj();
        Word(u+0x2ac)=t.body?P(body):0;
        Word(u+0x758)=t.motion?P(motion):0;
        std::memcpy(&Word(u+0xb0),t.pose+4,12);
        std::memcpy(&Word(u+0xcc),t.previous,12);
        Word(u+0xd8)=Bits(t.scale);
        std::memcpy(motion+12,t.velocity,12);
        Word(u+0x154)=t.air?16:1;Word(u+0x358)=t.jump?8:0;
        Call(0x7038f0,{t.valid?u:0},{P(p),Bits(t.span)});Dump(p,3);
    }
};
} // namespace physbody
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return physbody::Run<physbody::Original>(argc,argv);
}
