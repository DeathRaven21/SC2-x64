#include "recon_target_host.h"
#include "air_think_fixture.h"
#include "../src/moho/PlatoonNeuralAir.h"
#include "../src/moho/PlatoonNeuralSurface.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/NeuralNetwork.h"
#include "../src/moho/SimConsole.h"

namespace airThink {
struct Driver : reconTarget::Native {
    struct Rules : porder::Rules {
        EntityCategory command;
        EntityCategory ParseCategory(const char* name) override {
            EntityCategory out;
            if (!std::strcmp(name,"DEFENSE") || !std::strncmp(name,"SILO ",5)) return out;
            for (int j=0;j<N;++j) out.mSet.Add(32+j);
            return out;
        }
        const EntityCategory& LookupCategory(const char* name) const override {
            return !std::strcmp(name,"COMMAND")?command:empty;
        }
    } rules;
    Plan plan;
    CAiBrain alternate;
    aibrain64::Army first{alternate,&sim};
    CAiBrain& NetworkOwner() { return plan.Shared()?alternate:game.self; }
    HeightMap elevation{128,128};
    STIMap ground{elevation};
    std::uint8_t cells[128*128]{};
    PathGrid grid{128,128,{0,0},cells};
    PathGrids paths;
    CInfluenceMap influence;
    PlatoonTask* current=nullptr;
    template<class T> void Set(const char* name,T v) {
        dynamic_cast<TSimConVar<T>&>(*CSimConCommand::Find(name)).Get(sim)=v;
    }
    explicit Driver(Plan t) : reconTarget::Native(t.Scene()),plan(t) {
        sim.mRules=&rules;sim.mMap=&ground;sim.mArmies={&game.army,&game.enemy,&game.army};
        ground.SetWater(Trial{11}.Water(),Trial{11}.Height());
        paths.regions.resize(8,&grid);paths.costs.resize(8,&grid);
        sim.mPathGrids=&paths;
        if (t.Shared()) sim.mArmies[0]=&first;
        game.enemy.mConstant.mIndex=1;
        game.army.mVariable.mSets[2].Add(1);
        game.self.mCommandSpending=nullptr;
        game.self.mVictoryCondition="supremacy";
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        for (int j=0;j<10;++j) influence.mCells[0].mObserved[1].mValues[j]=t.Score(j);
        Run(game.vm,fixture);
        Check(platoon.Attach(Global(game.L,"p")));
        for (int i=0;i<N;++i) {
            auto& u=units[i];
            Check(u.CScriptObject::Attach(Global(game.L,t.Script(i))));
            u.mVariable.mUnknown64=t.Done(i);
            u.GetAttributes().mValues[14]=u.GetAttributes().mValues[16]=0;
            types[i]->mPhysics.mMaxSpeed=0;
        }
        actor.mVariable.mTransform28.position={8,1,8};
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        actor.mVariable.mUnknown1C[0]=100;
        auto& gun=*attacker.mWeapons[0];
        gun.mEnabled=true;
        gun.mAttributes.mDamage=12;
        gun.mAttributes.mRateOfFire=.5f;
        gun.mAttributes.mMaxRadius=25;
        if (t.surface) {
            types[0]->mAI.mGuardScanRadius=25;
            attacker.mPrimary=&gun;
        }
        bp.mProjectilesPerOnFire=1;
        rules.command.mSet.Add(33);
        SIM_RegisterVariables();
        Set(t.Naval()?"AI_NeuralCutoffNaval":t.Land()?"AI_NeuralCutoff":"AI_NeuralCutoffAir",t.Cut()?.5f:1.25f);
        Set(t.Naval()?"AI_NeuralFriendMultNaval":t.Land()?"AI_NeuralFriendMult":"AI_NeuralFriendMultAir",t.Scale());
        Set(t.Naval()?"AI_NeuralRethinkTimeNaval":t.Land()?"AI_NeuralRethinkTime":"AI_NeuralRethinkTimeAir",t.Rethink());
        Set(t.Naval()?"AI_AnnounceNeuralNavalWeights":t.Land()?"AI_AnnounceNeuralWeights":"AI_AnnounceNeuralAirWeights",t.Announce());
        Set("AI_NeuralUseRandom",t.Random());
        rng.mTwister.Seed(t.Seed());
    }
    bool Read() {
        std::string source,kind;
        if (!bpdata::Read(stdin,game.L,source,kind)) return false;
        plan.Validate(kind);
        lua_setglobal(game.L,"data");
        return true;
    }
    void Begin() {
        if (plan.Cache()) NetworkOwner().AddNeuralNetwork(plan.Key(),34,plan.Width(),plan.Outputs()).mTrainingCount=51;
        auto& root=*platoon.mController;
        root.mType=ESkirmishPlatoonTaskType(plan.Type());
        Check(!root.Execute());
        current=dynamic_cast<PlatoonTask*>(root.mThread->mTaskTop);
        Check(current);
        current->mPhase=2;
    }
    bool Step(int step) {
        return plan.surface?Tick(dynamic_cast<PlatoonNeuralSurfaceTask*>(current),step)
                           :Tick(dynamic_cast<PlatoonNeuralAirTask*>(current),step);
    }
    template<class Task> bool Tick(Task* task,int step) {
        Check(task);
        if (plan.Retarget() && step==1)
            if (auto* target=task->mOrders.mTarget.Get()) target->mVariable.mUnknown115=true;
        if (plan.Drop() && step==1)
            for (int j=1;j<N;++j) units[j].mVariable.mUnknown115=true;
        Value(task->Execute());
        Value(task->mPhase);
        Value(task->mThinkCount);
        Value(task->mChecked);Value(task->mDecision.mAttacked);
        Value(task->mDecision.mAction);
        if constexpr (std::is_same_v<Task,PlatoonNeuralSurfaceTask>) {
            Value(Bits(task->mAbilityTime));
            Value(task->mDecision.mLandFlag74);
        }
        Value(task->mTrainingCount);
        auto* u=task->mOrders.mTarget.Get();
        Value(u?u->mConstant.mEntity.value:0);
        for (float v:{task->mElapsed,task->mMergeTime,task->mCarrierTime}) Value(Bits(v));
        std::printf("[%s] ",platoon.mText134.c_str());
        if (!step) {
            Value(rng.mTwister.mIndex);
            auto* net=NetworkOwner().FindNeuralNetwork(plan.Key());
            Value(net?net->mHidden.mNodes:0);
            auto origin=task->mOrders.mOrigin;
            if (net) {
                Value(Bits(origin.x));Value(Bits(origin.y));Value(Bits(origin.z));
                Value(task->mOrders.mUnits.mMembers.size());
                for (auto* e:task->mOrders.mUnits.mMembers) Value(e->mConstant.mEntity.value);
            }
            for (auto* vector:{&task->mData.mInputs,&task->mData.mOutputs,&task->mData.mFriendly,&task->mData.mHostile}) {
                Value(vector->size());
                for (float f:*vector) Value(Bits(f));
            }
        }
        return task->mPhase==3;
    }
    void Finish() {
        Run(game.vm,"result=tostring(calls)..'/'..tostring(actor.clears)..'/'..tostring(circles)");
        std::printf("events=%s ",Result(game.vm).c_str());
        Report();
        Close();
    }
};
} // namespace airThink

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    cmdr::Log log;
    gpg::GetLogBuffer()->AddTarget(&log);
    int result=airThink::Cases<airThink::Driver>(argc,argv);
    gpg::GetLogBuffer()->RemoveTarget(&log);
    return result;
}
