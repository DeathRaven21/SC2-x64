#include "worldview_native.h"
#include "../src/moho/WeaponBlueprint.h"
#include "worldattack_fixture.h"

namespace worldselect {
struct Check : Native {
    using Native::Native;
    void Test(const AttackPlan& p) {
        auto& a=units[0];
        auto& b=units[1];
        auto* bp=static_cast<RUnitBlueprint*>(orders.rules->AtOrdinal(p.owner));
        a.mBlueprint=bp;
        b.mBlueprint=static_cast<RUnitBlueprint*>(orders.rules->AtOrdinal(p.structure?3:5));
        auto& data=a.mUnitVariable;
        data.mMovement=ERuleBPUnitMovementType(p.movement);
        data.mFlags68[1]=p.overlay;
        a.mLayer=ELayer(p.layer);
        b.mLayer=ELayer(p.targetLayer);
        b.mFlags=p.flags;
        a.mPosition={12.5f,3,18.5f};
        view.cursor=b.mPosition={22.5f,-14,18.5f};
        RWeaponBlueprint weapon("test",orders.rules);
        weapon.mTargetPathType=EPathMoveType(p.pathType);
        bp->mResolvedWeapons.push_back(&weapon);
        data.mWeapons.resize(1+p.secondary);
        auto& info=data.mWeapons[0];
        if (p.filter==1) info.mUnknown00.mSet.Add(5);
        if (p.filter==2 || p.filter==3) info.mUnknown28.mSet.Add(p.filter==3?4:5);
        if (p.filter==4) info.mTargetRestrictByLayer[0].mSet.Add(5);
        if (p.filter==5) info.mTargetRestrictByLayer[4].mSet.Add(5);
        info.mLayer=ELayer(p.weaponLayer);
        info.mUnknown12C=p.enabled;
        info.mUnknown120=p.min;
        info.mUnknown124=p.max;
        if (p.secondary) {
            auto& second=data.mWeapons[1];
            second.mLayer=ELayer(31);
            second.mUnknown12C=true;
            second.mUnknown124=10;
        }
        for (UserUnit* to:{static_cast<UserUnit*>(nullptr),units+1,units+2})
            for (bool range:{false,true}) Show(world.CanAttack(a,to,range));
        bp->mResolvedWeapons.pop_back();
    }
};
} // namespace worldselect
int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::fighters);
    catalog.Publish();
    worldselect::Attacks<worldselect::Check>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
