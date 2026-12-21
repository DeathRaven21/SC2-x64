#include "damage_force.h"
namespace force {
struct Driver : World {
    void Step(const Trial& t) {
        Begin(t);
        CDamage d(sim);
        lua_settop(L,0);
        d.mMethod=CDamage::AREA_EFFECT;
        if (t.source<3) d.mInstigator.Set(Obj(t.source));
        d.mOrigin=t.origin;d.mMinMaxRadius.mMin=t.inner;
        d.mType=category;d.mAmount=t.amount;
        d.mDamageFriendly=t.friendly;d.mDamageSelf=t.self;d.mDamageNeutral=t.neutral;
        std::printf("%u ",U(d.Force(sim)));
        Trace();
    }
};
} // namespace force
int main(int argc,char** argv) { return force::Run<force::Driver>(argc,argv); }