#include "weapon_script.h"
#include "firetask_fixture.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"

namespace firetask {
using namespace Moho;
struct Attacker : IAiAttacker {
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { std::abort(); }
    UnitWeapon* WeaponAt(unsigned) const override { std::abort(); }
    void SetTargetTaskWaiting(UnitWeapon&,bool waiting) override { std::putchar(waiting?'w':'r'); }
};
struct Silo : IAiSiloBuild {
    int amount=0;
    int Ammo(int slot) override { Check(slot==0);std::putchar('a');return amount; }
    bool Full(int) override { std::abort(); }
    const RWeaponBlueprint* WeaponBlueprint(int) override { std::abort(); }
};

struct Native : weaponvm::Script {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    RUnitBlueprint body{"unit",&spec};
    RWeaponBlueprint bp{"test",&spec};
    STIMap map{8,8};
    Sim sim;
    Unit owner{&sim};
    Attacker attacker;
    Silo silo;
    CTaskStage stage;
    CTaskThread* thread;
    Native() : Script(setup) {
        Check(!CFireWeaponTask::InstanceCount());
        {
            CFireWeaponTask empty;
            Check(!empty.mThread && !empty.mUnit && !empty.mWeapon && !empty.mTicks);
            Check(CFireWeaponTask::InstanceCount()==1);
        }
        sim.mMap=&map;
        bp.mRequiresAmmo=true;
        owner.mSiloBuild=&silo;
        owner.mAttacker=&attacker;
        owner.mConstant.mBlueprint=&body;
        weapon.InitializeAim(owner,bp,nullptr,0);
        weapon.mFlags7C=1;
        weapon.mTask=std::make_unique<CFireWeaponTask>(weapon);
        Check(weapon.mTask->mUnit==&owner && weapon.mTask->mWeapon==&weapon);
        Check(CFireWeaponTask::InstanceCount()==1);
        thread=stage.NewThread(weapon.mTask.get(),false);
    }
    ~Native() {
        stage.DestroyThreads();
        weapon.mTask.reset();
        Check(!CFireWeaponTask::InstanceCount());
    }
    void Label(const char* name) {
        bp.mLabel=name ? name : "";
        weapon.mAttributes.mBlueprint=name ? &bp : nullptr;
        std::printf("{%s}",weapon.mAttributes.Label().c_str());
    }
    void Reset(const Sample& s) {
        weapon.mTask->Wake(0,false);thread->mPending=3;
        weapon.mTask->mTicks=int(s.ticks);
        owner.mUnknown9B2=false;
        owner.mUnitVariable.mUnknown20=s.busy ? 1LL<<UNITSTATE_Busy:0;
        owner.GetAttributes().mFireState=EFireState(s.state);
        bp.mManualFire=s.manual;silo.amount=s.ammo;
        weapon.mAimCounter=0;weapon.mAimReady=s.ready;weapon.mTrajectoryClear=s.clear;
        weapon.mAttributes.mRateOfFire=s.rate;
        weapon.mAttributes.SetMaxRadius(s.inRange ? 10:1);
        weapon.mTarget.mType=s.valid ? STITARGET_Position:STITARGET_None;
        weapon.mTarget.mPosition={2,0,2};
        if (!s.active) thread->StartWaiting();
    }
    void Enable(bool value) { weapon.SetEnabled(value); }
    void Execute() { Print(weapon.mTask->Execute()); }
    void Tick() { stage.Tick(); }
    void Trace() {
        Print(U(thread->mWaiting)+2*U(weapon.mEnabled)+4*U(owner.mUnknown9B2));
        Print(thread->mPending);
        Print(weapon.mTask->TicksRemaining());Print(weapon.ReloadProgress());
        Print(weapon.mAimCounter);
    }
};
} // namespace firetask
int main(int argc,char** argv) { return firetask::Cases<firetask::Native>(argc,argv); }
