#include "weapon_script.h"
#include "weaponfire_fixture.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/WeaponBlueprint.h"

namespace weaponfire {
using namespace Moho;
struct Army : SimArmy {
    CArmyStats stats;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return &stats; }
};

struct Native : weaponvm::Script {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    } spec;
    RWeaponBlueprint bp{"weapon",&spec};
    Army army;
    Unit owner;
    Native() : Script(setup) {
        owner.mArmy=&army;
        weapon.mUnit=&owner;
        weapon.mBlueprint=&bp;
        weapon.mTarget.mType=STITARGET_Position;
    }
    void Shoot(const Sample& s) {
        owner.mStatsName=s.name;
        owner.mTrackWeaponStats=s.stats;
        owner.mUnitVariable.mUnknown04[2]=s.blocked;
        owner.mUnitVariable.mUnknown20=s.knockback ? 1LL<<UNITSTATE_InKnockback : 0;
        owner.mVariable.mTransform28.position=s.source;
        bp.mMaxRadius=s.range;
        weapon.mTarget.mPosition=s.dest;
        if (s.notify) weapon.OnGotTarget();
        weapon.Fire();
        Print(weapon.mAimCounter);
    }
    void Stats(const char* key) {
        auto* item=army.stats.GetItem(key,false);
        if (!item) std::putchar('-');
        else { Print(item->mType.load());Print(U(item->mValue.load())); }
    }
};
} // namespace weaponfire
int main(int argc,char** argv) { return weaponfire::Cases<weaponfire::Native>(argc,argv); }
