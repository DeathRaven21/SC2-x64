#include "cmdr_native.h"
#include "anti_silo_fixture.h"
#include "../src/moho/AiSiloBuild.h"
#include "../src/moho/PlatoonSilo.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/WeaponBlueprint.h"

namespace antiSilo {
using namespace aibrain64;
struct Driver : cmdr::Native {
    AiSkirmishResourceManager local{sim};
    CAiSiloBuildImpl silo;
    RWeaponBlueprint bp{"anti",&catalog};
    UnitWeapon weapon;
    Case c;
    explicit Driver(Case t) : cmdr::Native(cmdr::Scenario{4}),c(t) {
        base.mResources=&local;
        for (auto r:{ECON_ENERGY,ECON_MASS}) local.Credit(t.Local(r),ESKIRMISHRES_Slush,r);
        actor.mVariable.mUnknown115=false;
        actor.mSkirmishBase=t.Base()?&base:nullptr;
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.Allowed()?~0u:0);
        bp.mAmmo.mBuildTime=t.Seconds();
        bp.mAmmo.mEnergyCost=t.Cost(0);
        bp.mAmmo.mMassCost=t.Cost(1);
        weapon.mBlueprint=&bp;weapon.mEnabled=true;
        silo.mUnit=&actor;
        silo.mInfo[1]={&weapon,t.Full()?2:0,2};
        silo.mInfo[2]={&weapon,0,2};
        actor.mSiloBuild=t.Silo()?&silo:nullptr;
        if (t.Busy() || t.Other()) Check(silo.Build(t.Busy()?1:2));
    }
    void NoLiveLauncher() {
        for (auto& unit:units) unit.mVariable.mUnknown115=true;
        auto& root=*platoon.mController;
        root.mType=ESKIRMISHPLATOONTASK_AntiNuke;
        Check(!root.Execute());
        auto* task=dynamic_cast<PlatoonAntiNukeTask*>(root.mThread->mTaskTop);
        Check(task && !task->mLauncher.Get() && task->Execute()==kTaskDone);
        Close();
        actor.mSiloBuild=nullptr;
        base.mResources=nullptr;
    }
    void RunCase() {
        auto& root=*platoon.mController;
        root.mType=ESKIRMISHPLATOONTASK_AntiNuke;
        Check(!root.Execute());
        auto* task=dynamic_cast<PlatoonAntiNukeTask*>(root.mThread->mTaskTop);
        Check(task);
        Value(task->mLauncher.Get()==&actor);Value(task->mWeapon==&weapon);
        actor.mVariable.mUnknown115=c.Dead();
        Value(task->Execute());Report();
        Close();
        actor.mSiloBuild=nullptr;
        base.mResources=nullptr;
    }
};
} // namespace antiSilo

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    antiSilo::Driver(antiSilo::Case{0}).NoLiveLauncher();
    return antiSilo::Cases<antiSilo::Driver>(argc>1?std::atoi(argv[1]):768);
}
