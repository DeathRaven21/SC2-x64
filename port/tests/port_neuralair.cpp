#include "recon_target_host.h"
#include "neural_air_fixture.h"
#include "../src/moho/PlatoonNeuralOrders.h"

namespace airOrder {
struct Driver : reconTarget::Native {
    struct Rules : porder::Rules {
        TrialData trial{};
        U count=0;
        EntityCategory ParseCategory(const char* text) override {
            std::printf("[%s] ",text);
            auto mask=trial.OrdinalMask(text,count++);
            EntityCategory out;
            for (U i=0;i<4;++i) if ((mask>>i)&1) out.mSet.Add(33+i);
            return out;
        }
    } rules;
    TrialData t;
    std::unique_ptr<NeuralAirOrders> orders;
    explicit Driver(TrialData data) : reconTarget::Native(data.Scene()),t(data) {
        sim.mRules=&rules;rules.trial=t;
        Run(game.vm,script);
        Check(actor.CScriptObject::Attach(Global(game.L,"actor")));
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(~0u);
        auto type=ESkirmishPlatoonTaskType(t.Type());
        platoon.mController->mType=type;
        if (t.UsePlan())
            plan.mPlatoonPlan={{type,.25f},{ESKIRMISHPLATOONTASK_NeuralAirAttack,1.25f},{type,.875f}};
        else strategy.mArchetype=nullptr;
    }
    void Begin() {
        orders=std::make_unique<NeuralAirOrders>(platoon);
        Check(platoon.mFlag12F && orders->mStrategy==&strategy);
        Check(orders->mUnits.Link().mNext==&entities.mEntitySets);
        std::printf("%s ",orders->mName.c_str());
        Value(orders->mMode);Value(Bits(orders->mRadius));Value(Bits(orders->mSearchRadius));
        Value(Bits(orders->mAggressiveness));
        auto& priorities=platoon.mSquads[0]->mTargetPriorities;
        Check(priorities.size()==1);
        for (auto* c:{&priorities[0],&orders->mCategory,&orders->mAll})
            for (int i=1;i<N;++i) Value(c->mSet.Contains(32+i));
        orders->mOrigin=cmdr::Vec(t.Origin());
        orders->mSearchRadius=t.Radius();
    }
    void Describe() {
        auto* u=orders->mTarget.Get();
        Value(u?u->mConstant.mEntity.value:0);
    }
    void Acquire() {
        Value(orders->Acquire(platoon,NeuralAirAction(t.Action())));
        Describe();
    }
    void Issue() {
        if (auto* u=orders->mTarget.Get();u && t.n%3==1) u->mVariable.mUnknown115=true;
        orders->Issue(platoon,NeuralAirAction(t.Action()));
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
} // namespace airOrder
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return airOrder::Cases<airOrder::Driver>(argc>1?std::atoi(argv[1]):768);
}
