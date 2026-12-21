#include "recon_target_host.h"
#include "surface_power_fixture.h"
#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/PlatoonNeuralSurface.h"
#include "../src/moho/PlatoonUnitAbility.h"

namespace surfacePower {
using namespace aibrain64;
struct Driver : reconTarget::Native, IAiCommandILDispatch {
    struct Rules : porder::Rules {
        bool visible=false;
        EntityCategory ParseCategory(const char*) override {
            EntityCategory out;
            if (visible) for (int j=1;j<=3;++j) out.mSet.Add(32+j);
            return out;
        }
    } rules;
    AiSkirmishResourceManager local{sim};
    CUnitCommandIL urgent[2];
    std::unique_ptr<RAbilityBlueprint> powers[3];
    void Wake() override { ++wakes; }
    void DetachAll() override { std::abort(); }

    explicit Driver(Plan t) : reconTarget::Native(t.Scene()) {
        sim.mRules=&rules;
        rules.visible=t.Enemy();
        local.AddType(spec.mSkirmishResourceType,ECON_ENERGY,.5f,-1.f);
        local.Credit(17,spec.mSkirmishResourceType,ECON_ENERGY);
        base.mResources=&local;
        if (t.Base()) platoon.mSkirmishBase=&base;
        types[0]->mBlueprintId="ucx0103";
        types[0]->mAI.mGuardScanRadius=300.f;
        attacker.mPrimary=attacker.mWeapons[0].get();
        attacker.mPrimary->mEnabled=true;
        attacker.mPrimary->mAttributes.mMaxRadius=300.f;
        for (U j=0;j<3;++j) {
            powers[j]=std::make_unique<RAbilityBlueprint>(Plan::Name(j),&catalog);
            powers[j]->mResourceId.mName=Plan::Name(j);
            powers[j]->mResource.mOnActivate.mSourceAmount=t.Cost();
        }
        for (U i=0;i<1u+t.Pair();++i) {
            auto& u=units[i?4:0];
            u.mArmy=&game.army;
            u.mVariable.mLayer=LAYER_Land;
            u.mVariable.mTransform28.position=cmdr::Vec(t.Position(i));
            u.mCommandIL=urgent+i;urgent[i].mUnit=&u;u.mDispatchIL=this;
            u.mUnitVariable.mAbilities.resize(3);
            for (U j=0;j<3;++j) {
                auto& info=u.mUnitVariable.mAbilities[j];
                info.mBlueprint=powers[j].get();
                info.mEnabled=t.Ready(i,j);
                info.mActivated=t.Active(i);
            }
            if (i) platoon.Assign(u,SQUADCLASS_Attack);
        }
    }
    void RunTask(Plan t) {
        auto& root=*platoon.mController;
        root.mType=ESKIRMISHPLATOONTASK_NeuralLandAttack;
        Check(!root.Execute());
        auto* task=dynamic_cast<PlatoonNeuralSurfaceTask*>(root.mThread->mTaskTop);
        Check(task);
        task->mPhase=4;task->mGoal=cmdr::Vec(t.Goal());
        task->mAbilityTime=t.AbilityTime();
        task->mDecision.mAction=t.Action();
        task->mDecision.mAttacked=t.Attacked();
        Value(task->Execute());Value(Bits(task->mAbilityTime));
        while (root.mThread->mTaskTop!=task) {
            auto* use=dynamic_cast<PlatoonUseAbilityTask*>(root.mThread->mTaskTop);
            Check(use && use->mUnit.Get()==&actor);
            std::printf("%s ",use->mAbility.c_str());
            Check(root.mThread->PopTask());
        }
        Value(wakes);Value(porder::Native::db.mCommands.size());
        std::vector<CUnitCommand*> commands;
        for (auto& q:urgent) {
            Value(q.mCommands.size());
            for (auto& item:q.mCommands) {
                auto* c=item.Get();
                Check(c && c->mData.Push());
                lua_getfield(game.L,-1,"AbilityId");
                std::printf("%s ",lua_tostring(game.L,-1));
                lua_pop(game.L,2);
                Value(c->mConstant.mId);
                if (std::find(commands.begin(),commands.end(),c)==commands.end()) commands.push_back(c);
            }
        }
        for (auto* command:commands) delete command;
        Check(porder::Native::db.mCommands.empty() && !lua_gettop(game.L));
    }
};
} // namespace surfacePower
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return surfacePower::Cases<surfacePower::Driver>(argc>1?std::atoi(argv[1]):420);
}
