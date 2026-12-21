#include "weapon_script.h"
#include "weaponassign_fixture.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"

namespace weaponassign {
using namespace Moho;
struct Attacker : IAiAttacker {
    UnitWeapon* slots[2]{};
    UnitWeapon* primary=nullptr;
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { return 2; }
    UnitWeapon* WeaponAt(unsigned i) const override { Check(i<2);return slots[i]; }
    UnitWeapon* PrimaryWeapon() const override { return primary; }
};
struct Native : weaponvm::Script {
    struct Spec : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    struct Army : SimArmy {
        Sim* GetSim() const override { return nullptr; }
        CAiBrain* GetBrain() const override { return nullptr; }
        CArmyStats* GetStats() override { return nullptr; }
    } army;
    CAiReconDBImpl recon;
    RUnitBlueprint body{"unit",&spec};
    RWeaponBlueprint bp{"test",&spec};
    STIMap map{8,8};
    Sim sim;
    Unit owner{&sim},victim{&sim};
    Entity plain{&sim};
    ReconBlip blip{&sim};
    Attacker attacker;
    UnitWeapon competitor;
    CTaskStage stage;
    CTaskThread* thread;
    explicit Native(FILE* f) : Script(setup) {
        sim.mLogFile=f;sim.mMap=&map;
        owner.mConstant.mEntity.value=0x80000003;
        owner.mAttacker=&attacker;owner.mArmy=&army;army.mRecon=&recon;
        owner.mConstant.mBlueprint=&body;
        unsigned id=0x8000001e;
        for (auto* e:Targets()) if (e) {
            e->mConstant.mEntity.value=++id;
            e->mVariable.mLayer=LAYER_Land;
            e->mConstant.mBlueprint=&body;
        }
        attacker.slots[0]=&competitor;attacker.slots[1]=&weapon;
        for (auto* item:attacker.slots) {
            item->InitializeAim(owner,bp,nullptr,0);
            item->mFlags7C=127;
            item->mAttributes.SetMaxRadius(0);
        }
        weapon.mTask=std::make_unique<CFireWeaponTask>(weapon);
        thread=stage.NewThread(weapon.mTask.get(),false);
    }
    std::array<Entity*,5> Targets() { return {nullptr,&plain,&victim,&blip,&victim}; }
    ~Native() {
        stage.DestroyThreads();
        weapon.mTask.reset();
    }
    void Trace() {
        Print(U(weapon.mTarget.mType));Print(U(weapon.mTarget.mBone));
        auto* e=weapon.mTarget.mEntity.Get();
        Print(e?e->mConstant.mEntity.value:0u);
        Print(weapon.mTarget.mPosition.x);Print(U(weapon.mTarget.mMobile));
        Print(U(owner.mUnknown9B2)+2*U(owner.mAttackTarget.Get()==&blip)+
              4*U(thread->mWaiting)+8*U(weapon.mTrajectoryClear));
        Print(U(thread->mPending));Print(U(weapon.mMissCount));Print(weapon.mAimCounter);
        Print(weapon.mBlackList.empty()?0u:U(weapon.mBlackList.front().mTicks));
    }
    void Run(const Sample& s) {
        attacker.primary=s.primary==0?nullptr:s.primary==1?&competitor:&weapon;
        weapon.mEnabled=s.active;competitor.mEnabled=s.competes;
        owner.mVariable.mUnknown114=s.building;
        owner.mVariable.mTransform44.position.x=s.moving ? 1.f:0.f;
        owner.mUnknown9B2=false;weapon.mTrajectoryClear=true;
        bp.mValidateFiringTrajectory=s.moving;
        bp.mManualFire=s.manual;
        bp.mAboveWaterTargetsOnly=s.water==1;bp.mBelowWaterTargetsOnly=s.water==2;
        recon.mBlips.clear();
        recon.mBlips.emplace(victim.GetId().value,s.known?&blip:nullptr);
        weapon.mTask->Wake(0,false);thread->mPending=3;
        if (s.asleep) thread->StartWaiting();
        weapon.ClearBlacklist();
        weapon.BlacklistTarget(&plain);
        weapon.mMissCount=97;weapon.mAimCounter=31;
        CAiTarget target;
        target.mType=decltype(target.mType)(s.type);
        target.mEntity.Set(Targets()[s.which]);
        target.mPosition={s.x,1,2};target.mBone=16;target.mMobile=true;
        Print(U(target==weapon.mTarget));
        auto* selected=attacker.SelectWeapon(owner,target);
        Print(selected==&competitor?1u:selected==&weapon?2u:0u);
        weapon.SetTarget(target);
        Trace();
        weapon.mMissCount=61;weapon.mAimCounter=11;
        target.mBone=17;target.mMobile=false;
        if (s.type!=2) target.mPosition.x+=1;
        Print(U(target==weapon.mTarget));
        weapon.SetTarget(target);
        Trace();
        weapon.PickNewTargetAimSpot();
    }
    void Digest() {
        unsigned words[4]{};
        sim.mSync.Final(words);
        for (auto word:words) Print(word);
    }
};
} // namespace weaponassign
int main(int argc,char** argv) {
    return weaponassign::Cases<weaponassign::Native>(argc,argv,"weaponassign64.tmp");
}
