#include "cmdr_native.h"
#include "carrierbuild_fixture.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/PlatoonCarrierBuild.h"

namespace carrier {
using namespace aibrain64;
struct Transport : IAiTransport {
    mutable Unit cargo[9];
    int count=0;
    bool IsTeleporter() const override { return false; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool) override { std::abort(); }
    bool CanLoad(const RUnitBlueprint*) const override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
    void ResetPickup() override { std::abort(); }
    UnitSet Stored() const override {
        UnitSet result;
        for (int i=0;i<count;++i) result.Insert(cargo+i);
        return result;
    }
};

struct Native : cmdr::Native,AiSkirmishItemActions {
    Transport carrier;
    Case test;
    PlatoonCarrierBuildTask* task=nullptr;
    bool CanApply(Unit& u) override {
        Check(&u==&actor);
        Value(100);
        return test.Eligible();
    }
    void Apply(Unit& u,CAiBrain& brain) override {
        Check(&u==&actor && &brain==&game.self && u.mSkirmishItem==&item);
        Value(200);
    }
    explicit Native(Case value) : cmdr::Native({4}),test(value) {
        aibrain64::Run(game.vm,init);
        game.army.mConstant.mIndex=0;
        game.army.SetUnitCap(100);
        for (int i=0;i<N;++i) types[i]->mGeneral.mCapCost=i?0:test.Cost();
        actor.mTransport=&carrier;
        actor.mAlternateQueue=&queues[0];
        actor.mVariable.mUnknown1C[0]=test.Hp();
        actor.mVariable.mUnknown1C[1]=100;
        actor.mVariable.mUnknown115=test.Dead();
        actor.mUnitVariable.mUnknown20=test.Building()?32:0;
        actor.mSkirmishBase=test.Base()?&base:nullptr;
        actor.mSkirmishItem=test.Busy()?&item:nullptr;
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(test.Allowed()?-1:0);
        item.mActions=this;
        base.mState->mFactories->mBrain=&game.self;
        base.mState->mFactories->mItems.push_back(&item);
        for (int i=0;i<9;++i) {
            auto& unit=carrier.cargo[i];
            unit.mConstant.mEntity.value=40+i;
            unit.mConstant.mBlueprint=types[1].get();
            unit.mArmy=&game.army;
            unit.mSim=&sim;
        }
        task=new PlatoonCarrierBuildTask(*platoon.mController,&actor);
    }
    bool Step(int tick) {
        actor.mVariable.mTransform28.position=cmdr::Vec(test.At(tick));
        carrier.count=test.Stored(tick);
        if (tick && test.Kill()) actor.mVariable.mUnknown115=true;
        if (tick && test.Expire()) WEAK_InvalidateAll(actor.IUnit::mWeakHead);
        auto result=task->Execute();
        Value(result);Value(task->mPhase);Value(task->mCargo.mMembers.size());
        Value(task->mCarrier.Get()==&actor);
        Trace();
        return result>=0;
    }
    void Finish() {
        auto& all=game.army.mPlatoons;
        Value(all.size());
        if (!all.empty()) {
            auto* group=all.front();
            auto* assigned=group->GetSquad(SQUADCLASS_Attack);
            Check(assigned && all.size()==1);
            Value(group->mController->mType);
            Value(assigned->mMembers.size());
            for (auto& unit:carrier.cargo) Value(unit.mPlatoon==group);
            game.army.Disband(*group);
        }
        actor.mTransport=nullptr;
        Close();
    }
};
} // namespace carrier
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return carrier::Run<carrier::Native>(argc,argv);
}
