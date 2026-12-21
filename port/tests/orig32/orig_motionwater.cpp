#include "motion_terrain_original.h"
#include "../motionwater_fixture.h"

namespace motionwater {
static void __stdcall Changed(U,const char* name,const char**,const char**) {
    Check(!std::strcmp(name,"OnLayerChange"));
}
struct WaterDriver : Original {
    void Begin(const Trial& t) {
        Original::Begin(t);
        bp[0x778/4]=Bits(t.rollDamping);
        bp[0x77c/4]=Bits(t.rollStability);
        bp[0x74c/4]=Bits(t.crossing);
        bp[0x750/4]=Bits(t.duration);
        auto* u=unit.words;
        std::memcpy(u+0xa0/4,&pose,28);
        u[0x154/4]=t.layer;
        std::memcpy(u+0x318/4,&t.states,8);
        motion[0x54/4]=Bits(t.depth);
        motion[0x58/4]=Bits(t.dive);
        std::memcpy(motion+0x68/4,&t.tilt,12);
        std::memcpy(motion+0xcc/4,&t.derivative,12);
        std::memcpy(motion+0x30/4,&t.speed,12);
        std::memset(motion+0x128/4,0,60);
    }
    void Layer() { Call(0x7be510,{P(motion)}); }
    void Water() { Call(0x7bcef0,{P(motion)},{P(&pose),P(&pose)}); }
    void Trace() {
        Word(unit.words[0x154/4]);Word(motion[0x90/4]&255);
        Block(motion+0x128/4,15);
        Block(motion+2,4);
        Block(motion+0xc0/4,6);
        Block(motion+0x68/4,3);
        Block(&pose,7);
    }
};
} // namespace motionwater
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x766990,reinterpret_cast<void*>(motionwater::Changed));
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    return motionwater::Cases<motionwater::WaterDriver>(argc>1 ? std::atoi(argv[1]):4096);
}
