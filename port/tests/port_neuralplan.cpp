#include "childplan_native.h"
#include "neuralplan_fixture.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/PlatoonNeuralAir.h"
#include "../src/moho/PlatoonNeuralSurface.h"

namespace commandplan {
struct Neural {
    static constexpr size_t Count=3;
    inline static std::unique_ptr<AiSkirmishStrategicManager> strategy;

    static std::array<RType*,Count> Describe() {
        strategy=std::make_unique<AiSkirmishStrategicManager>();
        auto* air=bptest::Describe<PlatoonNeuralAirTask>();
        auto* land=bptest::Describe<PlatoonNeuralLandAttackTask>();
        auto* sea=bptest::Describe<PlatoonNeuralNavalAttackTask>();
        Require(!air->mSerLoadConstruct && !land->mSerLoadConstruct && !sea->mSerLoadConstruct);
        return {air,land,sea};
    }
    static void Finish() { strategy.reset(); }

    template<class A> static void Bind(A& a) {
        rootplan::Context::Bind(a,strategy.get());
        // Direct pointer reader and the archive-in-ECX forwarding path.
        for (int i=0;i<2;++i) {
            auto* alias=strategy.get();
            if constexpr (std::is_same_v<A,BinaryReadArchive>) alias=nullptr;
            archive_fields::TransferUnowned(a,alias);
            Require(alias==strategy.get());
        }
    }
    template<class Plan,class Link>
    static void Verify(Plan& t,NeuralCase d,Slot slot,Link link) {
        auto point=[&](Vector3& v,unsigned n) {
            slot(v.x,d.Number(n));
            slot(v.y,-d.Number(n+1));
            slot(v.z,d.Number(n+2));
        };
        auto category=[&](EntityCategory& c,unsigned n) {
            auto& set=c.mSet;
            if (slot.check) Require(set.mWords.size()==1 && set.mWords[0]==(1u<<d.Bit(n)));
            else set.Add(d.Bit(n));
        };
        auto& o=t.mOrders;
        slot(o.mStrategy,d.Flag(3) ? strategy.get():nullptr);
        point(t.mGoal,0);
        point(t.mExtra.mPoint50,3);
        point(t.mPosition,6);
        point(o.mOrigin,9);
        slot(t.mExtra.mStrings,d.Strings());
        if (slot.check) Require(t.mRoute.size()==d.Points());
        else t.mRoute.resize(d.Points());
        for (U i=0;i<d.Points();++i) point(t.mRoute[i],12+3*i);
        slot(t.mMoving,d.Flag(0));
        slot(t.mChecked,d.Flag(1));
        slot(o.mRadius,d.Number(1));
        slot(o.mSearchRadius,d.Number(2));
        link(o.mTarget,1);
        slot(t.mElapsed,d.Number(3));
        slot(t.mMergeTime,d.Number(4));
        slot(t.mExtra.mUnknownB0,d.Number(5));
        slot(t.mCarrierTime,d.Number(6));
        slot(t.mThinkCount,int(d.i*3));
        slot(t.mDecision.mAction,int(d.i%16)-1);
        slot(t.mData.mInputs,d.Samples(0));
        slot(t.mData.mOutputs,d.Samples(1));
        slot(t.mData.mFriendly,d.Samples(2));
        slot(t.mData.mHostile,d.Samples(3));
        category(o.mCategory,0);
        if constexpr (std::is_same_v<Plan,PlatoonNeuralAirTask>) {
            if (!slot.check || d.Present(0)) {
                slot(o.mName,d.Id(2));
                slot(o.mMode,int(d.Layer()));
            } else Require(o.mName.empty());
        } else {
            Require(o.mNaval!=d.Land());
            if (d.Land()) {
                slot(o.mHasEngineer,d.Flag(5));
                slot(t.mAbilityTime,d.Number(7));
                slot(t.mDecision.mLandFlag74,(!slot.check || d.Present(0)) && d.Flag(6));
            }
        }
        slot(t.mDecision.mAttacked,(!slot.check || d.Present(0)) && d.Flag(4));
        auto* actor=o.mTarget.Get();
        if (!slot.check) {
            if (actor) o.mUnits.Insert(actor);
        } else if (actor && d.Present(1))
            Require(o.mUnits.mMembers.size()==1 && o.mUnits.mMembers[0]==actor);
        else Require(o.mUnits.mMembers.empty());
        if (!slot.check || d.Present(2)) category(o.mAll,1);
        else Require(o.mAll.mSet.mWords.empty());
        slot(o.mAggressiveness,slot.check && !d.Present(3) ? 1.f:d.Number(8));
        slot(t.mTrainingCount,slot.check && !d.Present(3) ? 0u:(0x81000000u+d.i));
    }
    template<class Link>
    static void Fields(PlatoonTask& task,Case data,Slot slot,Link link) {
        NeuralCase d{data};
        if (d.Air()) Verify(dynamic_cast<PlatoonNeuralAirTask&>(task),d,slot,link);
        else Verify(dynamic_cast<PlatoonNeuralSurfaceTask&>(task),d,slot,link);
    }
};
} // namespace commandplan

int main(int argc,char** argv) {
    using Test=commandplan::Native<commandplan::Neural,commandplan::Neural>;
    return simarmy::Cases<Test>(argc>1 ? std::atoi(argv[1]):512,"neuralplan64.tmp");
}
