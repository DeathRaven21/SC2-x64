#include "unit_runtime.h"
#include "../unitvelocity_fixture.h"

namespace velocity {
using namespace bvser32;
static U __thiscall Count(U* self) { return self[1]; }
static void Test(const Case& d) {
    unit32::Unit u;
    unit32::Entity e;
    U motion[0x130/4]{};
    std::memcpy(motion+12,&d.velocity,12);
    Word(u.Obj()+0x758)=d.motion ? P(motion):0;
    Word(u.Obj()+0x358)=d.move;
    for (U p:{e.Obj(),u.Entity()}) {
        std::memcpy(reinterpret_cast<void*>(p+0xa8),&d.position,12);
        std::memcpy(reinterpret_cast<void*>(p+0xc4),&d.previous,12);
        Word(p+0xd0)=floats::Bits(d.scale);
        Word(p+0x14c)=d.layer;
        V v{};
        Call(Word(Word(p)+0x48),{0,p},{P(&v)});
        floats::Print(v);
    }
    U slots[7]{},attacker[]{P(slots),d.weapons};
    slots[6]=P(reinterpret_cast<void*>(Count));
    Word(u.Obj()+0x848)=d.attacker ? P(attacker):0;
    floats::Print(Call(0x79c970,{u.Obj()}));
}
} // namespace velocity

int main(int argc,char** argv) {
    if (!LoadOriginal(OriginalPath(argc,argv))) return 2;
    return velocity::Run(argc,argv,velocity::Test);
}
