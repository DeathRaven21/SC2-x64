#include "motion_terrain_original.h"
#include <float.h>
#include "../motionsurface_fixture.h"

namespace motionsurface {
static void __stdcall Changed(U,const char*,const char**,const char**) {}
struct Driver final : Original {
    U rng[625]{};
    void Init(const Sample& t) {
        Begin(t);
        Call(0x411580,{t.seed,0,P(rng)});sim[0x924/4]=P(rng);
        bp[0x778/4]=Bits(t.rollDamping);bp[0x77c/4]=Bits(t.rollStability);
        bp[0x72c/4]=Bits(t.slope);bp[0x754/4]=Bits(t.accel);
        bp[0x7a0/4]=Bits(t.wobble);bp[0x7a4/4]=Bits(t.limit);
        bp[0x734/4]=Bits(t.diveSpeed);
        bp[0xb4/4]=Bits(1);bp[0xbc/4]=bp[0xc0/4]=Bits(.49f);
        bp[0xc4/4]=Bits(1.5f);bp[0xc8/4]=Bits(3);bp[0xcc/4]=Bits(2.5f);
        auto* u=unit.words;
        std::memcpy(u+0xa0/4,&pose,28);
        u[0x154/4]=t.layer;u[0x18c/4]=U(t.fall)<<8;
        std::memcpy(u+0x318/4,&t.states,8);
        motion[0x48/4]=Bits(t.altitude);
        motion[0x60/4]=Bits(t.ceiling);motion[0x64/4]=Bits(t.climb);
        motion[0x54/4]=Bits(t.depth);motion[0x58/4]=Bits(t.dive);
        std::memcpy(motion+0x68/4,&t.tilt,12);
        std::memcpy(motion+0xcc/4,&t.derivative,12);
        std::memcpy(motion+0x30/4,&t.speed,12);
        std::memcpy(motion+0x3c/4,&t.prior,12);
        std::memcpy(motion+0xf0/4,&t.target,12);
        motion[0x74/4]=t.goal;motion[0x7c/4]=1;motion[0x80/4]=t.states&2048 ? 2:3;
        agent[0x18/4]=t.proceed;agent[0x34/4]=Bits(t.slope);
        agent[0xc/4]=Bits(7.25f);agent[0x10/4]=Bits(8.125f);
    }
    void Step(const Sample& t,U j) {
        sim[0x920/4]=t.tick+j;
        if (t.jump) Call(0x7beaa0,{},{P(motion),P(&pose)});
        else if (t.hover) Call(0x7bd730,{},{P(motion),P(&pose)});
        else Call(0x7be130,{0,0,0,0,0,P(motion)},{P(&pose)});
        Word(unit.words[0x154/4]);Word(unit.words[0x318/4]);
        Block(motion+0x78/4,3);Block(motion+0x54/4,2);
        for (U off:{0x30,0xc0,0xcc,0xd8,0xe4,0xf0,0x68,0x108}) Block(motion+off/4,3);
        Block(&pose,7);Word(motion[0x90/4]&255);Word(rng[624]);
        Block(motion+0x60/4,2);Word(motion[0x48/4]);Word(motion[2]);
        std::memcpy(unit.words+0xa0/4,&pose,28);
    }
    ~Driver() {
        if (auto p=unit.words[0x2ac/4]) Call(0xbbc8a0,{},{p});
    }
};
} // namespace motionsurface
int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    bvser32::Redirect();
    HookJump(0x766990,reinterpret_cast<void*>(motionsurface::Changed));
    for (unsigned f:{0x1098040,0x1098090,0x1098220}) Call(f);
    _controlfp(_PC_53,_MCW_PC);
    unsigned n=argc>1 ? std::atoi(argv[1]):4096;
    motionsurface::Run<motionsurface::Driver>(n);
    _controlfp(_PC_24,_MCW_PC);
    motionsurface::Ascent<motionsurface::Driver>();
    return motionsurface::Run<motionsurface::Driver>(n);
}
