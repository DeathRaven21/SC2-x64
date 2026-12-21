#include "weapon_script.h"
#include "acquiretarget_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandDispatch.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"

namespace acquire {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory empty;
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"BENIGN") || !std::strcmp(name,"MOBILE"));
        return empty;
    }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
// Keep the scripted weapon under the test Lua state's ownership.
struct Attacker : CAiAttackerImpl {
    UnitWeapon* scripted=nullptr;
    unsigned WeaponCount() const override { return 2; }
    UnitWeapon* WeaponAt(unsigned i) const override { return i==1?scripted:CAiAttackerImpl::WeaponAt(i); }
};
struct Dispatch : IAiCommandDispatch {
    void Wake() override { Print(U(0xd00)); }
};
struct Native : weaponvm::Script {
    Rules rules;
    Army army,enemy;
    CAiReconDBImpl recon;
    RUnitBlueprint body{"unit",&rules};
    RWeaponBlueprint bp{"test",&rules};
    HeightMap heights{16,16};
    STIMap map{heights};
    SpatialDB db{16,16};
    gpg::BitArray2D mask{16,16};
    BuildOccupancy space{map,mask,mask,&db};
    Sim sim;
    Unit owner{&sim},victim{&sim},parent{&sim};
    Entity plain{&sim};
    ReconBlip blip{&sim};
    CCommandDB commands{&sim};
    EntityDB indexed;
    Dispatch dispatch;
    CUnitCommandQueue orders{&owner};
    CUnitCommand cmd;
    CUnitCommandQueue queue{&owner};
    Attacker attacker;
    CAiAttackerImpl pa;
    UnitWeapon* competitor;
    CTaskStage stage;
    CTaskThread* thread;
    Native() : Script(setup) {
        std::fill_n(heights.Data(),17*17,384);
        sim.mRules=&rules;sim.mMap=&map;sim.mOccupancy=&space;
        owner.mConstant.mEntity.value=3;
        owner.mAttacker=&attacker;owner.mArmy=&army;army.mRecon=&recon;
        owner.mConstant.mBlueprint=&body;owner.mVariable.mTransform28.position={2,0,2};
        owner.mVariable.mTransform44=owner.mVariable.mTransform28;
        owner.mCommandQueue=&queue;queue.mCommands.emplace_back(&cmd);
        parent.mAttacker=&pa;
        enemy.mConstant.mIndex=1;army.mVariable.mSets[ALLIANCE_Enemy].Add(1);
        blip.mPerArmy.resize(1);blip.mPerArmy[0].mFlags=4;blip.mSource.Set(&victim);
        for (Entity* e:{static_cast<Entity*>(&victim),&plain}) {
            e->mConstant.mEntity.value=e==&victim?5:7;
            e->mVariable.mLayer=LAYER_Land;e->mArmy=&enemy;
            e->mVariable.mTransform28.position={e==&victim?3.f:4.f,0,2};
            e->mConstant.mBlueprint=&body;
        }
        owner.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        sim.mLua=state.Get();sim.mCommandManager=&commands;sim.mEntities=&indexed;
        Check(indexed.Index(victim));owner.mDispatch=&dispatch;
        attacker.mUnit=&owner;attacker.scripted=&weapon;
        attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
        competitor=attacker.WeaponAt(0);
        bp.mHeadingArcRange=180;bp.mTrackingRadius=1.5f;
        for (auto* item:{competitor,&weapon}) {
            item->InitializeAim(owner,bp,nullptr,0);item->mAttacker=&attacker;
            item->mFlags7C=127;item->mAimDirection={};
            item->mAttributes.SetMaxRadius(4);item->mAttributes.mMaxHeightDiff=50;
        }
        competitor->mEnabled=false;
        weapon.mTargetPriorities.resize(1);weapon.mTargetPriorities[0].mSet.Add(0);
        weapon.mTask=std::make_unique<CFireWeaponTask>(weapon);
        thread=stage.NewThread(weapon.mTask.get(),false);
    }
    ~Native() {
        queue.mCommands.clear();
        stage.DestroyThreads();
        weapon.mTask.reset();
    }
    void Target(CAiTarget& t,U kind) {
        t.mType=kind==3?STITARGET_Position:kind?STITARGET_Entity:STITARGET_None;
        t.mEntity.Set(kind==1?&victim:kind==2?&plain:nullptr);
        t.mPosition={kind==3?7.f:3.f,3,2};
        t.mBone=-1;t.mMobile=false;
    }
    void Run(const Case& s) {
        attacker.mPrimary=s.primary==0?nullptr:s.primary==1?competitor:&weapon;
        attacker.mEvent=EAiAttackerEvent(s.acquired);
        owner.mUnitVariable.mUnknown20=s.state;owner.GetAttributes().mFireState=EFireState(s.hold);
        body.mAI.mAttacker.mNeedUnpack=s.unpack;
        owner.mVariable.mTransform44.position.x=s.moving?0.f:2.f;
        auto& list=owner.mGuardState->targets;
        list.resize(s.candidate?1:0);
        if (s.candidate) list[0].Set(&victim);
        owner.mParent.Set(s.parent?&parent:nullptr);
        weapon.mEnabled=s.enabled;owner.mUnknown9B2=false;
        bp.mManualFire=s.manual;bp.mStopOnPrimaryWeaponBusy=s.stop;bp.mPrefersPrimaryWeaponTarget=s.prefer;
        bp.mAutoInitiateAttackCommand=s.automatic;bp.mAlwaysRecheckTarget=s.recheck;
        bp.mRequiresUniqueTarget=s.unique;bp.mPrefersNonPrimaryWeaponTarget=s.ignorePrimary;
        bp.mTurreted=s.directional;bp.mTargetCheckInterval=s.interval;
        bp.mTargetType=s.projectile?RULEWTT_Projectile:RULEWTT_Unit;
        victim.mVariable.mTransform28.position.x=s.distant?13.f:3.f;
        recon.mBlips.clear();recon.mBlips.emplace(5,s.hidden?nullptr:&blip);
        weapon.mTask->Wake(0,false);thread->mPending=3;thread->StartWaiting();
        weapon.ClearBlacklist();weapon.BlacklistTarget(&plain);
        weapon.mMissCount=97;weapon.mAimCounter=31;
        Target(weapon.mTarget,s.current);Target(attacker.mDesired,s.desired);
        Target(competitor->mTarget,s.other);Target(pa.mDesired,2);
        CAcquireTargetTask task(&attacker,&weapon);
        owner.mCommandQueue=s.orders?&orders:&queue;
        Print(U(task.Execute()));
        if (s.orders) {
            Check(orders.mCommands.size()==1);
            auto* c=orders.Front();
            Print(U(c->mConstant.mId));Print(U(c->mVariable.mType));Print(U(c->mTarget.mEntity.Get()==&victim));
            orders.Clear();
            delete c;
        }
        Print(U(weapon.mTarget.mType));Print(U(weapon.mTarget.mBone));
        auto* e=weapon.mTarget.mEntity.Get();
        Print(e?e->mConstant.mEntity.value:0u);
        Print(weapon.mTarget.mPosition.x);Print(U(weapon.mTarget.mMobile));
        Print(U(owner.mUnknown9B2)+2*U(owner.mAttackTarget.Get()==&blip)+4*U(thread->mWaiting));
        Print(U(thread->mPending));Print(U(weapon.mMissCount));Print(weapon.mAimCounter);
        Print(weapon.mBlackList.empty()?0u:U(weapon.mBlackList.front().mTicks));
    }
    void Digest() {
        unsigned words[4]{};
        sim.mSync.Final(words);
        for (auto word:words) Print(word);
    }
};
} // namespace acquire
int main(int argc,char** argv) { return acquire::Cases<acquire::Native>(argc,argv); }
