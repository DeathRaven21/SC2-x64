#include "recon_target_host.h"
#include "neural_surface_fixture.h"
#include "../src/moho/PlatoonSurfaceOrders.h"

namespace surfaceOrder {
struct Driver : reconTarget::Native {
    struct Rules : porder::Rules {
        Trial trial{};
        U index=0;
        EntityCategory ParseCategory(const char* text) override {
            std::printf("[%s] ",text);
            auto mask=trial.Mask(text,index++);
            EntityCategory out;
            for (U i=0;i<4;++i) if ((mask>>i)&1) out.mSet.Add(33+i);
            return out;
        }
    } rules;
    Trial t;
    std::unique_ptr<NeuralSurfaceOrders> orders;
    explicit Driver(Trial data) : reconTarget::Native(data.Scene()),t(data) {
        sim.mRules=&rules;rules.trial=t;
        Run(game.vm,airOrder::script);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        auto type=ESkirmishPlatoonTaskType(t.Type());
        platoon.mController->mType=type;
        types[0]->mAI.mGuardScanRadius=25.f;
        attacker.mPrimary=attacker.mWeapons.front().get();
        attacker.mPrimary->mEnabled=true;attacker.mPrimary->mAttributes.mMaxRadius=t.Range();
        if (t.Engineer()) rules.empty.mSet.Add(32);
        if (t.UsePlan())
            plan.mPlatoonPlan={{type,.25f},{ESKIRMISHPLATOONTASK_NeuralAirAttack,1.25f},{type,.875f}};
        else strategy.mArchetype=nullptr;
    }
    void Begin() {
        orders=std::make_unique<NeuralSurfaceOrders>(platoon,t.Naval());
        Check(orders->mStrategy==&strategy && orders->mUnits.Link().mNext==&entities.mEntitySets);
        Value(platoon.mFlag12F);Value(orders->mHasEngineer);
        Value(Bits(orders->mRadius));Value(Bits(orders->mSearchRadius));
        Value(Bits(orders->mAggressiveness));
        auto& priorities=platoon.mSquads[0]->mTargetPriorities;
        Check(priorities.size()==1);
        for (auto* c:{&priorities[0],&orders->mCategory,&orders->mAll})
            for (int i=1;i<N;++i) Value(c->mSet.Contains(32+i));
        orders->mOrigin={8,1,8};orders->mSearchRadius=t.Radius();
    }
    void Describe() {
        auto* u=orders->mTarget.Get();
        Value(u?u->mConstant.mEntity.value:0);
    }
    void Acquire() {
        Value(orders->Acquire(platoon,NeuralSurfaceAction(t.Action())));
        Describe();
    }
    void Issue() {
        if (auto* u=orders->mTarget.Get();u && t.Change()) u->mVariable.mUnknown115=true;
        orders->Issue(platoon,NeuralSurfaceAction(t.Action()));
        Describe();
    }
    void Finish() {
        Run(game.vm,"result=tostring(actor.clears)");
        std::printf("clears=%s ",Result(game.vm).c_str());
        orders.reset();
        Close();
        for (int i=1;i<N;++i) {
            auto* head=units[i].IUnit::mWeakHead;
            Check(!head || head==&blips[i].mSource);
        }
    }
};
} // namespace surfaceOrder
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return surfaceOrder::Cases<surfaceOrder::Driver>(argc>1?std::atoi(argv[1]):1920);
}
