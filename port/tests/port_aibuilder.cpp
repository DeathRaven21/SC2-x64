#include "../src/moho/AiBuilder.h"
#include "../src/moho/BuilderArm.h"
#include "../src/moho/AniPose.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/CommandDB.h"
#include "../src/moho/CommandQueue.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/IssueCommand.h"
#include "../src/moho/ScmResource.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitMesh.h"
#include "aibuilder_fixture.h"
extern "C" {
#include <lua.h>
}

namespace aibuilder {
using namespace Moho;
struct Rules final : RRuleGameRules {
    EntityCategory categories[3];
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* name) const override {
        return categories[Category(name)];
    }
};
struct Army final : SimArmy {
    CAiBrain brain;
    CTaskStage stages[6];
    Army() { for (int i=0;i<6;++i) brain.mTaskStages[i]=stages+i; }
    Sim* GetSim() const override { Show(0xc1);return nullptr; }
    CAiBrain* GetBrain() const override { Show(0xc2);return const_cast<CAiBrain*>(&brain); }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    const Data& d;
    ScriptState vm;
    Rules rules;
    Sim sim;
    CCommandDB db{&sim};
    Army army;
    RUnitBlueprint bp{"builder",&rules};
    CAniPose pose,aim;
    Unit actor{&sim},other{&sim};
    CUnitCommand commands[7];
    CUnitCommandQueue queue{&actor};
    CAiBuilderImpl second;
    std::unique_ptr<IAiBuilder> owner;
    IAiBuilder* b=nullptr;

    static void Setup() { BUILDERARM_RegisterTypes(); }
    explicit Native(const Data& data) : d(data) {
        auto& bytes=scmtest::file;
        auto mesh=RScmResource::Create("arm.scm",gpg::CopyMemBuffer(bytes.data(),U(bytes.size())));
        Check(mesh!=nullptr);
        pose=CAniPose(1,mesh);aim=pose;
        auto state=sim.mLua=vm.Get();
        CScriptObject::Register(state);
        Check(!vm.Run(setup,"@fixture"));
        lua_getglobal(state,"unit");
        Check(actor.CScriptObject::Attach(LuaObject(state,-1)));
        lua_settop(state,0);
        sim.mRules=&rules;sim.mCommandManager=&db;
        actor.mActor=std::make_unique<CAniActor>(
            CAniActor::Pose(CAniActor::Pose{},&pose),CAniActor::Pose(CAniActor::Pose{},&aim));
        actor.mConstant.mEntity.value=5;actor.mArmy=&army;actor.mConstant.mBlueprint=&bp;
        other.mConstant.mEntity.value=6;other.mArmy=&army;other.mConstant.mBlueprint=&bp;
        bp.mBlueprintOrdinal=35;
        for (U i=0;i<3;++i) if (d.Bit(i)) rules.categories[i].mSet.Add(35);
        bp.mGeneral.mUseInitialRally=d.Rally();
        bp.mEconomy.mInitialRallyX=d.x;bp.mEconomy.mInitialRallyZ=d.z;
        auto& transform=actor.mVariable.mTransform28;
        std::memcpy(&transform.rotation,d.q,16);
        std::memcpy(&transform.position,d.p,12);
        owner=CreateAiBuilder(actor);actor.mBuilder=b=owner.get();
        second.mUnit=&other;other.mBuilder=&second;
        Check(LAiBuilderImpl::InstanceCount()==1 && !CAcquireRepairTargetTask::InstanceCount());
        auto* thread=static_cast<CAiBuilderImpl*>(b)->mThread.Get();
        Check(thread && thread->mStage==army.stages+3 && thread->mTaskTop->mOwned);
        Check(!b->IsEnabled() && b->ArmReady() && second.Dirty());
        b->SetEnabled(d.Enabled());b->SetDirty(false);
        Check(&b->Commands()==&static_cast<CAiBuilderImpl*>(b)->mCommands);
    }

    void Positions() {
        for (auto pos:{gpg::Vector3{},gpg::Vector3{-0.f,0,0},gpg::Vector3{d.p[0],d.p[1],d.p[2]}}) {
            b->SetBuildPosition(pos);
            auto v=b->BuildPosition();
            Print(v.x);Print(v.y);Print(v.z);
        }
        auto n=actor.Get("n");
        Show(U(n.PushArgument().ToInteger()));LuaPop(n.State(),1);
        b->SetSite({2,5},&bp);b->SetSite({1,7},&bp);b->RemoveSite({2,5});
        Check(static_cast<CAiBuilderImpl*>(b)->mSites.mEntries.size()==1);
        b->ClearSites();
        SOCellPos result{1,1};
        Check(!b->NearestSite(result) && !result.x && !result.z);
        Show(b->ArmReady());b->SetArmReady(false);Show(b->ArmReady());b->SetArmReady(true);
    }
    void State() {
        Show(b->Dirty());Show(b->Empty());Show(b->Size());Show(b->Contains(nullptr));
        for (int i=0;i<b->Size();++i) Show(b->At(i)->mConstant.mId);
        Check(!b->At(b->Size()));
        for (auto& cmd:commands) {
            Show(b->Contains(&cmd));Show(cmd.mDirty);Show(U(cmd.mUnits.mMembers.size()));
        }
    }
    void Commands() {
        auto& first=commands[6];
        first.mVariable.mType=EUnitCommandType(d.kind);queue.mCommands.emplace_back(&first);
        Show(b->HasBuildCommand());actor.mCommandQueue=&queue;Show(b->HasBuildCommand());
        queue.mCommands.clear();
        for (U i=0;i<6;++i) {
            auto& cmd=commands[i];
            cmd.mConstant.mId=int(0x22+i);
            cmd.mVariable.mType=i==1 || i==3?UNITCOMMAND_Move:UNITCOMMAND_TransportLoadUnits;
            if (i==2 || i==5) cmd.mTarget.mEntity.Set(&other);
            b->Insert(cmd,i==2?0:i==4?-2:-1);
            cmd.mDirty=false;
        }
        b->SetDirty(false);b->Prune();State();
        b->SetDirty(false);b->Remove(commands[1]);b->Insert(commands[5],-1);State();
        b->ClearCommands();State();
        Check(!b->At(-1));
    }
    void Rally() {
        b->SetDirty(false);
        b->Prune();
        Show(b->Dirty());Show(b->Size());
        auto* first=b->At(0);
        if (first) {
            Show(first->mUnknown14A);Show(first->mVariable.mType);
            auto& t=first->mVariable.mTarget;
            Show(t.mType);Show(t.mEntity.value);Print(t.mPosition.x);Print(t.mPosition.y);Print(t.mPosition.z);
        }
        second.SetEnabled(d.Bit(2));
        if (d.Bit(3)) actor.mUnit77C.Set(&other);
        other.mVariable.mUnknown115=d.Bit(4);
        auto& a=army.mVariable;
        a.mUnknown16C=d.Bit(6);
        a.mPoint164={3,5};a.mPoint174={-1,1};a.mUnknown170=d.Bit(7)?5:4.99f;
        SUnitCommand order(UNITCOMMAND_Patrol);order.mId=0x4123;
        if (d.Bit(8)) order.mTarget={STITARGET_Position,{0xf0000000u},{5,17,10}};
        CommandUnits group;group.Insert(&actor);group.Insert(&other);
        auto* c=UNIT_IssueRallyCommand(sim,order,group,d.Bit(5));
        Show(c!=nullptr);Show(b->Size());Show(second.Size());
        if (c) {
            Show(c->mUnknown14A);
            for (auto* e:c->mUnits.mMembers) Show(e->mConstant.mEntity.value);
        }
        b->ClearCommands();second.ClearCommands();
        delete c;delete first;
        for (int id:db.mRemoved) Show(id);
        Check(db.mCommands.empty());
    }
    void Arms() {
        b->SetEnabled(true);
        for (int i=0;i<d.Arms();++i) {
            RUnitBlueprintBuildArmManipulator def;
            def.mAimBone=d.Name(i,0);def.mPitchBone=d.Name(i,1);def.mYawBone=d.Name(i,2);
            def.mAutoInitiateRepairCommand=d.Auto(i);def.mYawSlew=d.Yaw(i);def.mPitchSlew=d.Pitch(i);
            b->AddArm(def);
        }
        auto& core=*static_cast<CAiBuilderImpl*>(b);
        Show(U(core.mArms.size()));Show(U(core.mRepairTasks.size()));Show(b->ArmReady());
        Check(CAcquireRepairTargetTask::InstanceCount()==int(core.mRepairTasks.size()));
        b->SetArmsEnabled(d.Bit(5));
        for (U i=0;i<core.mArms.size();++i) {
            auto* arm=b->GetArm(i);Check(arm==core.mArms[i].Get());
            Show(arm->mEnabled);Show(arm->mPriority);Show(arm->mAimBone);
            Print(arm->mYawStep);Print(arm->mPitchStep);
        }
        Check(!b->GetArm(U(core.mArms.size())) && !b->GetArm(~0u));
        actor.mParent.Set(&other);
        for (bool flag:{false,false,true,true}) {
            b->EnableRepairTasks(flag);
            TickAiStages(army);
            for (auto* t:core.mRepairTasks) {
                Check(t->mUnit==&actor && t->mBuilder==&core && !t->mOwned);
                Show(t->mThread->mWaiting);Show(t->mThread->mPending);
                t->mThread->mPending=12;
            }
        }
    }
    void Finish() {
        if (auto* first=b->GetArm(0)) {
            auto* current=actor.mActor.get();
            SetUnitMesh(actor,RResId(""),nullptr,false,1);
            Check(actor.mActor.get()==current && b->GetArm(0)==first);
            if (d.Bit(0)) {
                SetUnitMesh(actor,RResId(""),nullptr,true,1);
                b->SetArmsEnabled(true);
                Check(!b->GetArm(0));
            } else if (d.Bit(1)) {
                current->Destroy(first);
                Check(!b->GetArm(0));
                b->SetArmsEnabled(false);
            }
        }
        owner.reset();actor.mBuilder=nullptr;
        Check(!LAiBuilderImpl::InstanceCount() && !CAcquireRepairTargetTask::InstanceCount());
        Check(actor.mActor->mManipulators.Empty());
        army.stages[3].Tick();Check(army.stages[3].mRunning.Empty());
    }
};
} // namespace aibuilder
int main(int argc,char** argv) { return aibuilder::Cases<aibuilder::Native>(argc,argv); }
