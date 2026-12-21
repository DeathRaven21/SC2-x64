#include "attack_path_host.h"
#include "air_task_fixture.h"
#include "../src/moho/PlatoonNeuralAir.h"
#include "../src/moho/PlatoonCarrierBuild.h"
#include "../src/moho/PlatoonNeuralSurface.h"
#include "../src/moho/NavigationAgent.h"
#include "../src/moho/PlatoonTeleport.h"
#include "../src/moho/PlatoonTransportTask.h"

namespace airTask {
using namespace aibrain64;
using cmdr::Vec;
template<class Task> struct Driver : attackPath::Native {
    struct Agent : NavigationAgent {
        void JoinGroup(const std::weak_ptr<NavigationGroup>& g) override { mGroup=g; }
    } agent;
    std::shared_ptr<NavigationGroup> group=std::make_shared<NavigationGroup>();
    Plan plan;
    CPlatoon peer;
    Task* task=nullptr;
    explicit Driver(Plan t) : attackPath::Native(t.Scene()),plan(t) {
        sim.mArmies[0]=&game.army;
        platoon.mSquads[0]->mClass=SQUADCLASS_Attack;
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        actor.mUnitVariable.mUnknown20=plan.Teleporting()?1<<20:0;
        if (t.surface) {
            actor.mNavigationAgent=&agent;
            if (t.Grouped()) agent.JoinGroup(group);
            actor.mVariable.mLayer=t.Naval()?LAYER_Water:LAYER_Land;
            if (t.Naval() && t.Teleporting()) actor.mUnitVariable.mUnknown20=0;
            if (t.Transit()) {
                std::memset(grids.cost,0,sizeof(grids.cost));
                grids.region[101*128+110]=2;
                if (t.Path()%4==1) grids.cost[101*128+110]=255;
                for (auto& cell:influence.mCells)
                    for (int k=0;k<10;++k) cell.mObserved[1].mValues[k]=0;
                units[4].mVariable.mTransform28.position={125,4,11};
                types[4]->mAI.mBeaconRange=200;
                if (t.Gate()) catalog.empty.mSet.Add(36);
            }
            if (t.HasTech()) {
                auto& tech=game.army.mResearch[13];
                tech.mName="USP_NAVALTRANSPORT";
                tech.mFlags=t.TechReady()?2:0;
            }
            if (t.Blink() && t.Scene().Graph())
                utility.mTrees[t.Scene().GraphName()].mNodes["B"].mPosition={125,0,2};
        }
        Run(game.vm,script);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
    }
    void Configure() {
        game.army.mPlatoons={&platoon};
        if (plan.Join()) {
            peer.mArmy=&game.army;peer.mSim=&sim;
            peer.mController=std::make_unique<RootPlatoonTask>(peer);
            peer.mController->mType=ESkirmishPlatoonTaskType(plan.Type());
            peer.mFlag12F=true;
            team.mArmies={2};
            strategy.mDifficulty=3;
            game.army.mPlatoons.push_back(&peer);
        }
        if (plan.Carrier()) {
            task->mCarrierTime=3.f;
            catalog.empty.mSet.Add(32);
        }
        if (plan.Blink()) platoon.mSkirmishBase=&base;
        for (int j=0;j<plan.Size();++j) {
            auto& u=units[j];
            u.mArmy=&game.army;
            u.mVariable.mUnknown115=false;
            u.mVariable.mTransform28.position=Vec(attackPath::start);
            u.mUnitVariable.mMovement=ERuleBPUnitMovementType(2);
            u.mUnitVariable.mPathMove=EPathMoveType(5);
            u.mUnitVariable.mUnknown04[3]=u.mUnitVariable.mUnknown04[4]=3060;
            if (plan.surface) u.mVariable.mLayer=plan.Naval()?LAYER_Water:LAYER_Land;
            u.GetAttributes().mValues[27]=plan.Distance(j);
            types[j]->mGeneral.mJumpCooldown=plan.Cooldown();
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(plan.Caps(j));
            u.GetAttributes().mValues[28]=plan.Distance(j);
            types[j]->mGeneral.mMoveEnergyCost=plan.Energy();
            types[j]->mGeneral.mTeleportCooldown=plan.Cooldown();
            types[j]->mTransport.mTeleportTime=plan.Duration(j);
            if (j) (plan.Join()?peer:platoon).Assign(u,SQUADCLASS_Attack);
        }
    }
    void Begin() {
        auto& root=*platoon.mController;
        root.mType=ESkirmishPlatoonTaskType(plan.Type());
        Check(!root.Execute());
        task=dynamic_cast<Task*>(root.mThread->mTaskTop);
        Check(task);
        task->mGoal=Vec(plan.Goal());
        task->mPhase=plan.Phase();
        task->mMoving=plan.Moving();
        task->mMergeTime=plan.Merge()?7.5f:0.f;
        task->mElapsed=plan.Elapsed();
        if (plan.Transit()) task->mRoute={{115,2,11},task->mGoal};
        if (plan.Control()) Configure();
        if (plan.WithoutStrategy()) game.self.mCommandSpending=nullptr;
        if (plan.ChildDone()) task->mResult=EPlatoonResult(2);
        if constexpr (std::is_same_v<Task,PlatoonNeuralAirTask>)
            std::printf("%s ",task->mOrders.mName.c_str());
        else Value(plan.Type());
    }
    int Phase() { return task->mPhase; }
    void Step(int step) {
        auto v=task->mGoal;
        actor.mVariable.mTransform28.position=Vec(plan.At(step,{v.x,v.y,v.z}));
        Value(task->Execute());
        if (plan.Transit()) {
            auto* top=task->mThread->mTaskTop;
            if (auto* gate=dynamic_cast<PlatoonUseTeleportTask*>(top)) {
                Value(1);Show(gate->mGoal);
                units[4].mVariable.mUnknown115=true;
            } else if (auto* lift=dynamic_cast<PlatoonTransportTask*>(top)) {
                Value(2);Show(lift->mGoal);
            } else { Check(top==task);Value(0); }
            if (top!=task) Check(task->mThread->PopTask());
        }
        if (plan.Control()) {
            auto* top=task->mThread->mTaskTop;
            auto* build=dynamic_cast<PlatoonCarrierBuildTask*>(top);
            Value(build && build->mCarrier.Get()==&actor);
            Value(platoon.Units().mMembers.size());
            Value(game.army.mPlatoons.size());
            for (int j=0;j<plan.Size();++j) Value(units[j].mPlatoon==&platoon);
            if (game.army.mPlatoons.size()>1) Value(game.army.mPlatoons.back()->mController->mType);
        }
        Value(Phase());Value(task->mMoving);Value(task->mChecked);Value(task->mDecision.mAttacked);
        Value(task->mResult);Value(platoon.mFlag12F);
        for (float f:{task->mElapsed,task->mMergeTime,task->mCarrierTime}) Value(Bits(f));
        if constexpr (std::is_same_v<Task,PlatoonNeuralSurfaceTask>) {
            Value(Bits(task->mAbilityTime));Value(task->mDecision.mLandFlag74);
            Value(group->mFlag09);
        }
        Show(task->mPosition);Show(task->mGoal);
        Value(task->mRoute.size());
        for (auto p:task->mRoute) Show(p);
        std::printf("[%s] ",platoon.mText134.c_str());
        Report();
    }
    void Finish() {
        if (plan.Blink() && game.army.mPlatoons.size()>1)
            game.army.Disband(*game.army.mPlatoons.back());
        peer.mController.reset();
        Close();
    }
};
} // namespace airTask

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    int n=argc>1?std::atoi(argv[1]):688;
    if (int result=airTask::Cases<airTask::Driver<Moho::PlatoonNeuralAirTask>>(n)) return result;
    return airTask::Cases<airTask::Driver<Moho::PlatoonNeuralSurfaceTask>>(n,true);
}
