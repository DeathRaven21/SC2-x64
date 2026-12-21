#include "recon_target_host.h"
#include "nanite_plan_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/PlatoonNanite.h"

namespace nanitePlan {
using namespace aibrain64;
struct Driver : reconTarget::Native {
    struct Rules : porder::Rules {
        Case plan{};
        EntityCategory ParseCategory(const char* text) override {
            Check(!std::strcmp(text,"COMMAND, STRUCTURE"));
            std::printf("P ");
            EntityCategory out;
            for (int i=1;i<N;++i) if (plan.Included(i)) out.mSet.Add(32+i);
            return out;
        }
    } rules;
    AiMarkerUtility utility{&sim};
    PlatoonRogueNaniteTask* task=nullptr;
    explicit Driver(Case t) : reconTarget::Native(t.Scene()) {
        rules.plan=t;
        sim.mRules=&rules;sim.mGraphs=&utility;
        if (t.Marker()) utility.Add("RallyPoint",cmdr::Vec(t.Rally()),"rally");
        base.mPosition={8,4,8};base.mState->mRadius=t.Radius();
        platoon.mSkirmishBase=t.Bound()?&base:nullptr;
        platoon.mFlag12F=true;
        actor.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(t.CanIssue()?~0u:0);
        actor.mAttacker=&attacker;
        attacker.mWeapons.front()->mAttributes.mDamage=t.Damage();
        for (int i=1;i<N;++i) {
            auto& u=units[i];
            if (t.Own(i)) u.mArmy=&game.army;
            u.mVariable.mUnknown18=t.Flag(i)?2:0;
            u.mVariable.mUnknown114=t.Building(i);
            u.mVariable.mUnknown115=t.Dead(i);
            u.mUnitVariable.mUnknown20=t.Attached(i)?1<<14:0;
            u.mVariable.mUnknown1C[0]=t.Health(i);u.mVariable.mUnknown1C[1]=100.f;
        }
        auto& root=*platoon.mController;
        root.mType=ESKIRMISHPLATOONTASK_RogueNanite;
        Check(!root.Execute());
        task=dynamic_cast<PlatoonRogueNaniteTask*>(root.mThread->mTaskTop);
        Check(task && !task->mTarget.Get());
        Value(platoon.mFlag12F);Value(Bits(task->mThreshold));
        if (t.Holding()) task->mTarget.Set(units+1);
        Report();
    }
    int Step() {
        int result=task->Execute();
        Value(result);
        auto* target=task->mTarget.Get();
        Value(target?target->mConstant.mEntity.value:0);
        Report();
        return result;
    }
    void KillPrevious() { units[1].mVariable.mUnknown115=true; }
    void Finish() { Close(); }
};
} // namespace nanitePlan

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    return nanitePlan::Cases<nanitePlan::Driver>(argc>1?std::atoi(argv[1]):512);
}
