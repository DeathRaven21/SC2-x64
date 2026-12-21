#include "unit_runtime.h"
#include "../bombdrop_fixture.h"

namespace bombdrop {
using bvser32::Word;
using floats::Bits;
struct Original {
    U sim[0xb70/4]{},motion[0x130/4]{};
    unit32::Unit unit;
    void Check(Vec start,Vec velocity,Vec end,Vec gravity) {
        Vec result{};
        float physics[5]{gravity.x,gravity.y,gravity.z,.988f,0};
        Call(0x703aa0,{P(physics),0,0,0,P(&result),P(&velocity)},
             {P(&end),Bits(start.x),Bits(start.y),Bits(start.z)});
        Print(result);
        Word(P(sim)+0xab8)=P(physics);
        Word(unit.Obj()+0x1ac)=P(sim);Word(unit.Obj()+0x758)=P(motion);
        std::memcpy(motion+12,&velocity,12);
        std::memcpy(reinterpret_cast<void*>(unit.Obj()+0xb0),&start,12);
        Call(0x7dc990,{P(&result)},{unit.Obj(),Bits(end.x),Bits(end.y),Bits(end.z)});
        Print(result);
    }
};
} // namespace bombdrop
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    Call(0x10671e0);
    return bombdrop::Cases<bombdrop::Original>(argc,argv);
}
