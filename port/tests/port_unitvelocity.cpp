#include "../src/moho/Unit.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/AiAttacker.h"
#include "unitvelocity_fixture.h"

namespace velocity {
using namespace Moho;
struct Attacker final : IAiAttacker {
    U count=0;
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { return count; }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
};
static void Test(const Case& d) {
    Attacker attacker;
    Unit u;
    Entity e;
    CUnitMotion motion(u);
    motion.mVelocity=d.velocity;
    u.mUnitMotion=d.motion ? &motion:nullptr;
    u.mUnitVariable.mMovement=ERuleBPUnitMovementType(d.move);
    for (auto* p:{&e,static_cast<Entity*>(&u)}) {
        p->mVariable.mTransform28.position=d.position;
        p->mVariable.mTransform44.position=d.previous;
        p->mVariable.mUnknown60=d.scale;
        p->mVariable.mLayer=ELayer(d.layer);
        floats::Print(p->GetVelocity());
    }
    attacker.count=d.weapons;
    u.mAttacker=d.attacker ? &attacker:nullptr;
    floats::Print(u.WeaponCount());
}
} // namespace velocity

int main(int argc,char** argv) {
    return velocity::Run(argc,argv,velocity::Test);
}
