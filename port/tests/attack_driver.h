#pragma once
#include "weapon_script.h"
#include "attackdriver_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitMotion.h"
#include "../src/moho/WeaponBlueprint.h"

namespace attackdriver {
using namespace Moho;
struct Rules : RRuleGameRules {
    EntityCategory category,empty;
    bool engineer=true;
    RUnitBlueprint body{"actor",this};
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    const EntityCategory& LookupCategory(const char* name) const override {
        return (engineer && !std::strcmp(name,"ENGINEER")) || !std::strcmp(name,"DIRECTFIRE") ?
            category:empty;
    }
    RBlueprint* AtOrdinal(int ordinal) const override {
        Check(!ordinal);
        return const_cast<RUnitBlueprint*>(&body);
    }
    Rules() { category.mHelper.mRules=this;category.mSet.Add(0); }
};
struct Army : SimArmy {
    CAiBrain brain;
    CTaskStage stage;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
    CArmyStats* GetStats() override { return nullptr; }
    Army() { brain.mTaskStages[2]=&stage;mUnitSets.resize(1); }
};
struct Notice : Listener<EAiAttackerEvent> {
    void OnEvent(EAiAttackerEvent e) override { std::printf("E%u",unsigned(e)); }
};
struct Pulse : CTask {
    U count=0;
    Pulse() : CTask(nullptr) {}
    int Execute() override { ++count;return 1; }
};
struct Native : weaponvm::Script {
    Rules rules;
    RWeaponBlueprint bp{"test",&rules};
    Army army;
    HeightMap heights{16,16};
    STIMap map{heights};
    Sim sim;
    Unit owner{&sim},victim{&sim},engineer{&sim};
    Entity plain{&sim};
    ReconBlip blip{&sim};
    CUnitMotion motion{owner};
    CUnitCommand command;
    CUnitCommandQueue queue{&owner};
    std::unique_ptr<IAiAttacker> base;
    CAiAttackerImpl* a;
    UnitWeapon* w;
    Notice observer;
    Pulse pulse;
    explicit Native(const char* code=setup) : Script(code) {
        std::fill_n(heights.Data(),17*17,512);
        map.SetWater(true,0);sim.mMap=&map;sim.mRules=&rules;
        owner.mArmy=&army;owner.mCommandQueue=&queue;
        auto* body=&rules.body;
        owner.mConstant.mBlueprint=body;
        owner.mConstant.mEntity.value=0x81000001;
        victim.mConstant.mEntity.value=0x82000002;
        plain.mConstant.mEntity.value=0x82000003;
        blip.mConstant.mEntity.value=0x82000004;
        body->mAI.mGuardReturnRadius=5;body->mAI.mEscortDefendRadius=4;
        owner.mVariable.mTransform28.position={2,0,2};
        blip.mPerArmy.resize(1);Check(army.mUnitSets[0].Insert(&engineer).second);
        base=CreateAiAttacker(owner);owner.mAttacker=base.get();
        a=static_cast<CAiAttackerImpl*>(base.get());
        Check(a->Owner()==&owner && a->AttackEnabled() && a->mThread.Get());
        auto* thread=a->mThread.Get();
        Check(thread->mStage==&army.stage && thread->mTaskTop->mOwned);
        Check(LAiAttackerImpl::InstanceCount()==1);
        a->Subscribe(observer);
        a->Stage().NewThread(&pulse,false);
        bp.mMinRadius=1;bp.mMaxRadius=5;bp.mHoverOverAttackRange=3;bp.mAttackGroundTries=2;
        w=a->mWeapons.emplace_back(std::make_unique<UnitWeapon>()).get();
        w->InitializeAim(owner,bp,nullptr,0);w->mFlags7C=127;
        Check(w->CScriptObject::Attach(weapon.Table()));
    }
    void Prepare(const Sample& s) {
        auto vec=[](Point p) { return gpg::Vector3{p.x,p.y,p.z}; };
        auto p=vec(s.target);
        for (Entity* e:{&plain,static_cast<Entity*>(&victim),static_cast<Entity*>(&blip)}) {
            e->mVariable.mLayer=LAYER_Land;
            e->mVariable.mTransform28.position=p;
            e->mConstant.mBlueprint=&rules.body;
            e->mVariable.mUnknown115=false;
        }
        victim.mUnitVariable.mUnknown20=s.Bit(29)?1LL<<28:0;
        engineer.mBuildTarget.Set(s.Bit(28)?&victim:nullptr);
        engineer.mVariable.mUnknown115=s.Bit(27);engineer.mUnknown1A1=s.Bit(26);
        engineer.mVariable.mTransform28.position={2,0,6};
        blip.mSource.Set(s.kind==4?&victim:nullptr);
        blip.mPerArmy[0].mFlags=s.armyFlags;
        owner.mUnitMotion=s.Bit(16)?&motion:nullptr;
        owner.mUnitVariable.mUnknown20=s.Attack()?1LL<<3:0;
        owner.GetAttributes().mFireState=EFireState(s.n%3);
        owner.mGuardState->position=vec(s.guard);
        owner.mGuardState->escortPosition=vec(s.escort);
        owner.mGuardTarget.Set(s.Bit(14)?&engineer:nullptr);
        owner.mEscortTarget.Set(s.Bit(15)?&engineer:nullptr);
        auto& body=rules.body;
        body.mAir.mCanFly=s.Bit(12);body.mAir.mHoverOverAttack=s.Bit(13);
        body.mAI.mAttacker.mRequireFiringTrajectory=s.Bit(17);
        body.mAI.mAttacker.mRelocateToFire=s.Bit(18);
        auto& t=a->mDesired;
        Entity* targets[]{nullptr,&plain,nullptr,&victim,&blip,&blip,nullptr};
        t.mType=s.kind==0?0:s.kind==2?2:1;
        t.mEntity.Set(targets[s.kind]);t.mPosition=p;
        command.mVariable.mType=EUnitCommandType(s.order);
        command.mTarget.mType=1;
        command.mTarget.mEntity.Set(s.Bit(20)?static_cast<Entity*>(&blip):&plain);
        queue.mCommands.clear();
        for (U i=0;i<s.queue;++i) queue.mCommands.emplace_back(&command);
        w->mEnabled=s.Track();w->mAimCounter=s.n%4;
        w->mTrajectoryClear=s.Bit(19);
        w->mTarget={};a->mRetryTicks=s.retry;a->ResetEvent();
        plain.mVariable.mUnknown115=s.Bit(21);
        a->SetAttackEnabled(s.n%23!=0);
        Print(U(a->IsBeingReclaimedOrCaptured(&victim)));
        Print(U(a->IsBeingReclaimedOrCaptured(&blip)));
        Print(U(a->BeyondEscortRadius(t))+2*U(a->BeyondGuardRadius(t)));
        Print(U(owner.GetAttributes().mFireState==FIRESTATE_HoldGround));
        Print(owner.mGuardState->position);Print(owner.mGuardState->escortPosition);
        Print(blip.mPerArmy[0].mFlags);Print(U((blip.mPerArmy[0].mFlags&15)!=0));
        Print(w->mAttributes.mMaxRadiusSq);Print(w->mAttributes.mOffset);
    }
    void Tick() {
        army.stage.Tick();
        Print(U(a->mEvent));Print(U(a->mRetryTicks));Print(U(w->mTarget.mType));
        Print(w->mAimCounter);Print(pulse.count);
        Events();
    }
    void Digest() {
        U words[4]{};sim.mSync.Final(words);
        for (U word:words) Print(word);
        queue.mCommands.clear();
        owner.mGuardTarget.Set(nullptr);owner.mEscortTarget.Set(nullptr);
        owner.mAttacker=nullptr;base.reset();army.stage.Tick();
        Check(!pulse.mThread && !LAiAttackerImpl::InstanceCount());
    }
    static void Finish() { Check(!TaskInstanceCount() && !TaskThreadInstanceCount()); }
};
} // namespace attackdriver
