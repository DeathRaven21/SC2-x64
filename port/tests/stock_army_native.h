#pragma once
#include "stock_skirmish_native.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/EntityDBArchive.h"
#include "../src/moho/KoreReflection.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/AimManipulatorReflect.h"
#include "../src/moho/BuilderArm.h"
#include "../src/moho/UnitWeapon.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiBuilder.h"
#include "../src/moho/SimulationControl.h"
#include "../src/moho/ResearchTask.h"
#include "../src/moho/Platoon.h"
#include "../src/moho/PlatoonCommander.h"
#include "../src/moho/PlatoonEngineer.h"
#include "../src/moho/PlatoonEngineerSupport.h"
#include "../src/moho/PlatoonScout.h"
#include "../src/moho/PlatoonNeuralSurface.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <type_traits>

namespace stockarmy {
using namespace Moho;
using namespace gpg;
using stockskirmish::Require;

// This checkpoint owns one army. Keep the surrounding map, other army, and
// live actors bound to the session. Navigation tasks must get distinct
// addresses because the restored scheduler writes their thread pointers.
// Destroy that scheduler before releasing those tasks and the requests.
struct Copy {
    std::vector<std::unique_ptr<IAiNavigator>> navigators;
    std::vector<std::unique_ptr<CEconRequest>> requests;
    std::unique_ptr<CResearchCmdDB> research;
    CTaskStage stage;
    CArmyImpl army;

    IAiNavigator* Navigator(IAiNavigator* source) {
        if (dynamic_cast<CAiNavigatorLand*>(source)) navigators.push_back(std::make_unique<CAiNavigatorLand>());
        else if (dynamic_cast<CAiNavigatorAir*>(source)) navigators.push_back(std::make_unique<CAiNavigatorAir>());
        else throw std::logic_error("unexpected stock navigator");
        return navigators.back().get();
    }
};

template<class F> void Each(DListNode& ring,F visit) {
    for (auto* p=ring.mNext;p!=&ring;p=p->mNext) visit(p);
}

template<class Archive> void Transfer(Archive& a,Sim& sim,CArmyImpl& army,Copy* copy=nullptr) {
    constexpr bool read=std::is_same_v<Archive,BinaryReadArchive>;
    Kore::LuaArchive session(a,sim.mLua);
    auto root=[&](auto* p) {
        auto ref=REF_MakeDynamic(p);
        if constexpr (read) a.PreRegister(ref);
        else a.PreRegisterOwned(ref);
    };
    root(&sim);
    root(sim.mRules);
    root(const_cast<STIMap*>(sim.mMap));
    root(&sim.mTaskStage);
    root(&sim.mStage958);
    root(&sim.mStage96C);
    root(read ? &copy->stage:&sim.mStage994);
    root(sim.mArmies[0]);
    root(&army);
    for (auto& it:sim.mCommandManager->mCommands) root(it.second);
    Each(SIM_Control(sim).decals->mHandles,[&](auto* n){ root(static_cast<CDecalHandle*>(n)); });
    for (auto& [id,e]:sim.mEntities->Entries()) {
        root(e);
        auto* u=e->AsUnit();
        if (!u) continue;
        if (u->mAttacker) root(u->mAttacker);
        if (u->mNavigator) root(read ? copy->Navigator(u->mNavigator):u->mNavigator);
        if (u->mBuilder) root(u->mBuilder);
        if (u->mActor) Each(u->mActor->mManipulators,[&](auto* n){
            root(static_cast<IAniManipulator::Link*>(n)->owner);
        });
        for (unsigned i=0;i<u->WeaponCount();++i) if (auto* w=u->WeaponAt(i)) root(w);
    }
    archive_fields::Field(a,army);
    // Dispatch belongs to the army, its research thread to the world's
    // scheduler, and the commands to the research database. Read just this
    // army's thread and reconnect it to a detached stage.
    if constexpr (read) {
        archive_fields::TransferOwned(a,copy->research);
        std::unique_ptr<CTaskThread> thread;
        archive_fields::TransferOwned(a,thread);
        Require(thread && thread->mStage==&copy->stage,"research stage alias");
        thread->MoveToTailOf(thread->mWaiting ? &copy->stage.mWaiting:&copy->stage.mRunning);
        thread.release();
    } else {
        auto* dispatch=dynamic_cast<IResearchDispatchImpl*>(army.mResearchDispatch);
        Require(dispatch && dispatch->mThread && dispatch->mThread->mStage==&sim.mStage994,"research dispatch");
        RRef owner{};
        a.WritePointer(REF_Make(sim.mResearchCommands),kTrackOwned,&owner);
        a.WritePointer(REF_Make(dispatch->mThread),kTrackOwned,&owner);
    }

    // Requests are normally owned by the units. Supply those owner records
    // separately and check the economy ring already points to each one.
    Each(army.mEconomy->mRequests,[&](auto* node) {
        auto* request=static_cast<CEconRequest*>(node);
        if constexpr (read) {
            auto& dst=copy->requests.emplace_back();
            archive_fields::TransferOwned(a,dst);
            Require(dst.get()==request,"restored economy request identity");
        } else {
            RRef owner{};
            a.WritePointer(REF_Make(request),kTrackOwned,&owner);
        }
    });
}

inline void CheckStage(CTaskStage* before,CTaskStage* after,
                       CTaskThread* added=nullptr,CTaskThread* other=nullptr) {
    Require(after && after!=before && after->mUnk10==before->mUnk10,"restored task stage");
    auto compare=[&](DListNode& source,DListNode& target) {
        auto* next=target.mNext;
        // A complete game restore can append two known scenario coroutines
        // after the stage has already been restored. Compare every other link.
        auto skipAdded=[&] {
            while (next==added || next==other) {
                Require(static_cast<CTaskThread*>(next)->mStage==after,"post-load task owner");
                next=next->mNext;
            }
        };
        skipAdded();
        Each(source,[&](auto* node) {
            Require(next!=&target,"missing restored thread");
            auto* a=static_cast<CTaskThread*>(node);
            auto* b=static_cast<CTaskThread*>(next);
            next=next->mNext;
            skipAdded();
            Require(a!=b && b->mStage==after && a->mPending==b->mPending &&
                    a->mWaiting==b->mWaiting,"restored thread state");
            auto* t=b->mTaskTop;
            for (auto* s=a->mTaskTop;s;s=s->mNext) {
                Require(t && s!=t && s->mThread==a && t->mThread==b && s->mOwned==t->mOwned &&
                        typeid(*s)==typeid(*t),"restored task stack");
                t=t->mNext;
            }
            Require(!t,"unexpected restored task");
        });
        Require(next==&target,"unexpected restored thread");
    };
    compare(before->mRunning,after->mRunning);
    compare(before->mWaiting,after->mWaiting);
}

inline bool SamePoint(const Vector3& a,const Vector3& b) {
    return a.x==b.x && a.y==b.y && a.z==b.z;
}

inline void CheckPlans(CArmyImpl& source,CArmyImpl& target) {
    Require(!source.mPlatoons.empty() && source.mPlatoons.size()==target.mPlatoons.size(),"restored platoon count");
    bool commander=false,engineering=false,assist=false,scout=false,land=false;
    for (size_t i=0;i<source.mPlatoons.size();++i) {
        auto* old=source.mPlatoons[i];
        auto* p=target.mPlatoons[i];
        Require(p && p!=old && p->mArmy==&target &&
                p->mSim==source.mSim && p->mUniqueName==old->mUniqueName &&
                p->mSquads.size()==old->mSquads.size(),"restored platoon");
        auto* root=p->mController.get();
        auto* first=old->mController.get();
        Require(bool(root)==bool(first),"missing platoon controller");
        if (!root) continue;
        Require(root!=first && root->mPlatoon==p && first->mType==root->mType &&
                root->mThread && root->mThread->mStage==target.mBrain->mTaskStages[5],"restored controller");
        auto* prior=first->mThread->mTaskTop;
        auto* top=root->mThread->mTaskTop;
        auto* a=prior;
        bool command=false;
        for (auto* t=top;t!=root;t=t->mNext,a=a->mNext) {
            auto* child=dynamic_cast<PlatoonTask*>(t);
            auto* parent=child ? dynamic_cast<PlatoonTask*>(child->mNext):nullptr;
            Require(child && parent && child->mParentResult==&parent->mResult &&
                    child->mPlatoon==p && a && typeid(*a)==typeid(*child),"restored child plan");
            if (auto* c=dynamic_cast<PlatoonCommanderTask*>(child)) {
                auto& oldTask=dynamic_cast<PlatoonCommanderTask&>(*a);
                Require(c->mCommander.Get() && c->mCommander.Get()==oldTask.mCommander.Get() &&
                        c->mTarget.Get()==oldTask.mTarget.Get() && c->mPhase==oldTask.mPhase &&
                        c->mRadius==oldTask.mRadius && c->mHunkerId==oldTask.mHunkerId &&
                        c->mOverchargeId==oldTask.mOverchargeId && c->mEscapePodId==oldTask.mEscapePodId &&
                        c->mNanitesId==oldTask.mNanitesId,"restored commander plan");
                command=true;
            } else if (auto* e=dynamic_cast<PlatoonEngineerBuildTask*>(child)) {
                auto& oldTask=dynamic_cast<PlatoonEngineerBuildTask&>(*a);
                Require(e->mBuilder.Get()==oldTask.mBuilder.Get() && e->mBuilding==oldTask.mBuilding &&
                        e->mAttempts==oldTask.mAttempts && e->mSite.x==oldTask.mSite.x &&
                        e->mSite.y==oldTask.mSite.y && e->mSite.z==oldTask.mSite.z,"restored engineer plan");
                engineering=true;
            } else if (auto* e=dynamic_cast<PlatoonEngineerAssistTask*>(child)) {
                auto& oldTask=dynamic_cast<PlatoonEngineerAssistTask&>(*a);
                Require(e->mBuilder.Get()==oldTask.mBuilder.Get() && e->mPhase==oldTask.mPhase,
                        "restored engineer assist");
                assist|=e->mBuilder.Get()!=nullptr;
            } else if (auto* s=dynamic_cast<PlatoonLandScoutTask*>(child)) {
                auto& oldTask=dynamic_cast<PlatoonLandScoutTask&>(*a);
                Require(s->mTarget.Get()==oldTask.mTarget.Get() && s->mSearchRadius==oldTask.mSearchRadius &&
                        SamePoint(s->mDestination,oldTask.mDestination),"restored land scout");
                scout=true;
            } else if (auto* t=dynamic_cast<PlatoonNeuralLandAttackTask*>(child)) {
                auto& src=dynamic_cast<PlatoonNeuralLandAttackTask&>(*a);
                auto& orders=t->mOrders;
                auto& units=orders.mUnits.mMembers;
                auto& oldUnits=src.mOrders.mUnits.mMembers;
                Require(!orders.mNaval && orders.mStrategy==target.GetBrain()->GetStrategicManager() &&
                        orders.mStrategy!=src.mOrders.mStrategy && orders.mTarget.Get()==src.mOrders.mTarget.Get() &&
                        std::equal(units.begin(),units.end(),oldUnits.begin(),oldUnits.end()) &&
                        SamePoint(t->mGoal,src.mGoal) && SamePoint(t->mPosition,src.mPosition) &&
                        std::equal(t->mRoute.begin(),t->mRoute.end(),src.mRoute.begin(),src.mRoute.end(),SamePoint),
                        "restored land attack orders");
                Require(t->mDecision.mAction==src.mDecision.mAction && t->mThinkCount==src.mThinkCount &&
                        t->mTrainingCount==src.mTrainingCount && t->mData.mInputs==src.mData.mInputs &&
                        t->mData.mOutputs==src.mData.mOutputs && t->mData.mFriendly==src.mData.mFriendly &&
                        t->mData.mHostile==src.mData.mHostile,"restored land attack state");
                land=true;
            }
        }
        Require(a==first,"platoon controller chain");
        if (!command) continue;
        // Exercise the restored scheduler without issuing orders to borrowed
        // live units. The first wait step only sets a delay on this thread.
        auto* thread=root->mThread;
        auto delay=std::make_unique<PlatoonWaitTask>(dynamic_cast<PlatoonTask&>(*top));
        Require(delay->mOwned && thread->mTaskTop==delay.get(),"attach to restored commander");
        delay.release();
        root->Wake(0,false);
        Require(thread->Execute()==0 && thread->mPending==29 && thread->PopTask() &&
                thread->mTaskTop==top && first->mThread->mTaskTop==prior,"resume restored commander thread");
        commander=true;
    }
    Require(commander,"missing active commander");
    Require(engineering || source.mSim->mTick!=25,"missing engineer build child");
    Require(scout || source.mSim->mTick!=1000,"missing active land scout");
    Require(land || source.mSim->mTick!=1500,"missing active land attack");
    Require(assist || source.mSim->mTick!=2000,"missing active engineer assist");
}

inline void CheckBrain(CArmyImpl& source,CArmyImpl& target) {
    auto* prior=source.GetBrain();
    auto* b=target.GetBrain();
    Require(b && b!=prior && b->mArmy==&target && b->mSim==source.mSim,"restored AI brain");
    auto* L=source.mSim->mLua;
    Require(prior->Table().Push() && b->Table().Push() && !lua_rawequal(L,-2,-1) &&
            CScriptObject::Find(L,-2)==prior && CScriptObject::Find(L,-1)==b,"restored Lua brain table");
    lua_pop(L,2);
    for (int i=0;i<6;++i) CheckStage(prior->mTaskStages[i],b->mTaskStages[i]);
    auto* strategy=b->GetStrategicManager();
    Require(strategy && prior->GetStrategicManager()!=strategy && b->mCommandSpending==strategy &&
            strategy->mThread && strategy->mThread->mStage==b->mTaskStages[4],"restored AI strategy");
    auto* old=prior->GetStrategicManager()->FindBase("INITIAL");
    auto* base=strategy->FindBase("INITIAL");
    Require(old && base && base!=old && old->mState && base->mState &&
            base->mState->mBrain==b && base->mState->mBlueprint==old->mState->mBlueprint,"restored AI base");
    auto jobs=[&](AiSkirmishManager* src,AiSkirmishManager* dst) {
        Require(src && dst && src!=dst && dst->mBrain==b && dst->mThread &&
                dst->mThread->mStage==b->mTaskStages[4] && !src->mItems.empty() &&
                src->mItems.size()==dst->mItems.size(),"restored job manager");
        for (size_t i=0;i<src->mItems.size();++i) {
            auto* a=src->mItems[i];
            auto* d=dst->mItems[i];
            Require(d && a!=d && d->mBrain==b && d->mBlueprint==a->mBlueprint &&
                    d->mPriority==a->mPriority && d->mName==a->mName && d->mCount==a->mCount &&
                    d->mConditions==a->mConditions,"restored AI job");
        }
    };
    jobs(old->mState->mEngineers.get(),base->mState->mEngineers.get());
    jobs(old->mState->mFactories.get(),base->mState->mFactories.get());
    jobs(old->mState->mFormations.get(),base->mState->mFormations.get());
}

inline void CheckResearch(CArmyImpl& source,Copy& copy) {
    auto* a=dynamic_cast<IResearchDispatchImpl*>(source.mResearchDispatch);
    auto* b=dynamic_cast<IResearchDispatchImpl*>(copy.army.mResearchDispatch);
    Require(a && b && b!=a && b->mArmy==&copy.army && b->mQueue==copy.army.mResearchQueue &&
            b->mThread && b->mThread->mStage==&copy.stage && b->mThread->mPending==a->mThread->mPending &&
            b->mQueue->Commands().size()==a->mQueue->Commands().size(),"restored research dispatch");
    auto* old=dynamic_cast<CResearchScriptTask*>(a->mThread->mTaskTop);
    auto* task=dynamic_cast<CResearchScriptTask*>(b->mThread->mTaskTop);
    Require(bool(old)==bool(task),"restored research stack");
    if (!old) {
        Require(source.mSim->mTick!=25,"missing active research");
        return;
    }
    auto* command=task->mCommand;
    Require(task!=old && task->mThread==b->mThread && task->CTask::mNext==b && task->mOwned &&
            task->mResultOut==&b->mResult && task->mTech==old->mTech && task->mName==old->mName &&
            task->mDuration==old->mDuration && task->mArmy==&copy.army,"restored research task");
    Require(command && command!=old->mCommand && command==b->mQueue->Front() &&
            copy.research->Find(command->Id())==command && command->mArmy==&copy.army &&
            command->mConstant.mWord4==task->mTech,"restored research owner");
}

inline void Snapshot(Sim& sim,CArmyImpl& army) {
    auto instances=[] { return std::array<int,8>{CResearchTask::InstanceCount(),
        CResearchCommand::InstanceCount(),TaskInstanceCount(),TaskThreadInstanceCount(),
        CScriptObject::InstanceCount(),CPlatoon::InstanceCount(),PlatoonTask::InstanceCount(),CAiBrain::InstanceCount()}; };
    auto before=instances();
    for (auto* stage:army.GetBrain()->mTaskStages) {
        auto verify=[](auto* n) {
            for (auto* t=static_cast<CTaskThread*>(n)->mTaskTop;t;t=t->mNext) {
                auto* type=RTYPE_Lookup(&typeid(*t));
                Require(type && type->mSerSave && type->mSerLoad,"missing staged task serializer");
            }
        };
        Each(stage->mRunning,verify);
        Each(stage->mWaiting,verify);
    }
    auto file=std::shared_ptr<FILE>(std::tmpfile(),&std::fclose);
    Require(bool(file),"open temporary army archive");
    size_t refs;
    {
        BinaryWriteArchive a(file);
        Transfer(a,sim,army);
        Require(!a.mResets,"stock army write reset");
        for (auto& it:a.mPointers) Require((it.second>>30)!=kTrackUnowned,"unowned saved army reference");
        refs=a.mPointers.size();
    }
    auto length=std::ftell(file.get());
    Require(length>0,"empty army archive");
    std::rewind(file.get());
    {
        Copy copy;
        {
            BinaryReadArchive a(file);
            Transfer(a,sim,copy.army,&copy);
            Require(a.mPointers.size()==refs && std::ftell(file.get())==length,"army archive length");
            for (auto& entry:a.mPointers) Require(entry.mState!=kTrackUnowned,"unowned loaded army reference");
        }
        Require(!copy.requests.empty(),"missing economy requests");
        CheckResearch(army,copy);
        CheckBrain(army,copy.army);
        CheckPlans(army,copy.army);
    }
    Require(before==instances() && !lua_gettop(sim.mLua),"army archive teardown");
    std::printf("AI army restored tick %d\n",sim.mTick);
}

inline void Archive(Sim& sim,freshproduction::LocalClient& client) {
    CArmyImpl::RegisterArchive();
    ENTITYDB_RegisterArchive();
    AIM_RegisterReflection();
    SER_RunHelpers();
    auto* army=dynamic_cast<CArmyImpl*>(sim.mArmies.at(1));
    Require(army!=nullptr,"missing stock AI army");
    for (int tick=1;tick<=4001;++tick) {
        client.Advance();
        Require(sim.mTick==tick && !lua_gettop(sim.mLua),"live simulation after army archive");
        if (tick==25 || tick==100 || tick==500 || tick==1000 ||
            tick==1500 || tick==2000 || tick==4000) Snapshot(sim,*army);
    }
}
} // namespace stockarmy
