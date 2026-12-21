#include "height_map.h"
#include "classic_locale.h"
#include "unit_weapon.h"
#include "unit_runtime.h"
#include "ref_view.h"
#include "../weapontrajectory_fixture.h"

namespace trajectory {
using namespace bvser32;
using floats::Bits;
static void Set(U a,V v) { std::memcpy(reinterpret_cast<void*>(a),&v,12); }
static void Test(terrain32::Map& heights,const Case& d) {
    U map[0x1578/4]{P(&heights)},sim[0xb70/4]{0x1381b24},bp[0x3c0/4]{},motion[0x130/4]{};
    float phys[5]{0,d.gravity,0,.988f,0};
    Word(P(sim)+0xab8)=P(phys);
    Word(P(sim)+0x8d0)=P(map);
    Word(P(bp)+0x140)=d.enabled;
    Word(P(bp)+0x7c)=d.arc;
    Word(P(bp)+0xc4)=Bits(d.center);
    Word(P(bp)+0xc8)=Bits(d.range);
    Word(P(bp)+0xe8)=Bits(d.speed);
    Word(P(bp)+0xf0)=Bits(d.reduce);
    unit32::Unit owner;
    unit32::Entity entity;
    U u=owner.Obj(),e=entity.Obj();
    U emptyPose[0x84/4]{},pose=P(emptyPose);
    Word(u+0x82c)=P(&pose);
    Word(u+0xa0)=Bits(d.w);Word(u+0xa8)=Bits(d.y);
    Set(u+0xb0,d.from);Set(u+0xcc,d.previous);
    Word(u+0xd8)=Bits(1);
    Word(u+0x1b4)=Bits(1);Set(u+0x1c4,d.pending);
    Word(u+0x758)=d.motion ? P(motion):0;
    Set(P(motion)+0x30,d.velocity);
    Word(e+0x98)=Bits(1);Word(e+0xd0)=Bits(1);
    Set(e+0xa8,d.target);Set(e+0xc4,d.target-d.delta);
    weaponunit32::Weapon weapon;
    U p=weapon.Obj();
    Word(p+0x44)=P(sim);
    Word(p+0x48)=P(bp);
    Word(p+0x54)=u;
    Word(p+0xc8)=Bits(d.min*d.min);
    Word(p+0xcc)=Bits(d.max*d.max);
    Word(p+0xd0)=Bits(d.height);
    Set(p+0xe4,d.offset);
    Word(p+0x198)=15;
    Call(0x7dc4d0,{0,0,P(d.label)},{p});
    Call(0x7dc4d0,{},{p});
    reftest::Text label;
    Call(0x706b90,{p,0,0,0,P(&label)});
    std::printf("[%s]",reftest::Data(label));
    Call(0x4034a0,{0,p+0x180});
    Call(0x7dc500,{p,0,0,0,0,0,Bits(d.randomness)});
    Show(CallSSE(0x7dc510,{p}));
    Word(p+0xa0)=40;
    Call(0x7dc520,{p});
    for (U j=0;j<d.i%5;++j) Call(0x7dc530,{p});
    Show(Word(p+0xa0));
    Call(0x706bd0,{p,P(&d.direction),0,0,0,0,Bits(d.speed)});
    Word(p+0x10c)=U(!d.disabled)+256+(U(d.clear)<<24);
    Call(0x706c00,{p,0});
    Call(0x706bc0,{p,U(d.solution)});
    Call(0x706b80,{p,U(d.bone)});
    if (Call(0x706c10,{p})!=P(sim) || (Word(p+0x10c)&0xff00)) std::abort();
    floats::Print(*reinterpret_cast<V*>(p+0x80));
    Show(Word(p+0x8c));
    V aim{};
    Call(0x7de4b0,{p,0,0,0,P(&aim)});
    floats::Print(aim);
    float distance=d.saved;
    Show(Call(0x7def60,{0,0,0,0,p,P(&d.target)},{0}));
    Show(Call(0x7def60,{0,0,0,0,p,P(&d.target)},{P(&distance)}));
    floats::Print(distance);
    auto update=[&](U force) { Show(Call(0x7e1140,{0,0,0,0,0,p},{force})&255); };
    Show(Call(0x7e1290,{},{p,Bits(d.target.x),Bits(d.target.y),Bits(d.target.z)})&255);
    Show(Word(p+0x10c)>>24);
    update(1);
    Call(0x6a0b70,{p+0x5c,P(&d.target)});
    update(0);
    update(1);
    Word(p+0x5c)=1;
    Call(0x664000,{p+0x60,e});
    Show(Call(0x7e1190,{0,0,0,0,p+0x5c},{p})&255);
    Show(Call(0x7e1220,{0,0,0,0,e},{p})&255);
    Show(Word(p+0x10c)>>24);
    update(1);
    Call(0x664000,{p+0x60,0});
}
} // namespace trajectory

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    ClassicLocale32 locale;  // CRT floating-point dispatch and errno for out-of-domain pitch
    bvser32::Redirect();
    for (unsigned f:{0x10671e0,0x106c0c0,0x106c0a0,0x1098040,0x1098090,0x1098220}) Call(f);
    return trajectory::Run<terrain32::Map>(argc,argv,trajectory::Test);
}
