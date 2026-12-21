#include "ai_brain_lua.h"
#include "influence_host.h"
#include "skirmturn_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/AiSkirmishStrategicTask.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/BuildOccupancy.h"
#include <windows.h>

namespace skirmturn {
using namespace aibrain64;
struct Rules : Catalog {
    EntityCategory category;
    U calls=0;
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"MASSEXTRACTION"));
        return category;
    }
    EntityCategory ParseCategory(const char* key) override {
        Check(!std::strcmp(key,"FACTORY"));
        ++calls;
        return {};
    }
};
struct Native final : influence::Map,CAiReconDBImpl {
    using CAiReconDBImpl::Visibility;
    unsigned Visibility(gpg::Vector3 v,U mask) const override { return Visible(v.x,v.z,mask,sim.mTick); }
    Trial t;
    Rules rules;
    Sim sim;
    STIMap terrain{192,96};
    SpatialDB spatial{192,96};
    gpg::BitArray2D mask{192,96};
    BuildOccupancy space{terrain,mask,mask,&spatial};
    CAiBrain brain,other;
    Army army{brain,&sim},enemy{other,&sim};
    RAiSkirmishArchetypeBlueprint bp{"plan",&rules};
    AiSkirmishStrategicManager strategy{brain,sim,bp};
    AiSkirmishTeamManager team;
    AiSkirmishBase bases[3];
    AiSkirmishEvent destroyed,full;
    AiSkirmishStrategicTask task{strategy};
    explicit Native(Trial test) : t(test) {
        sim.mMap=&terrain;
        sim.mRules=&rules;
        sim.mOccupancy=&space;
        sim.mArmies={&enemy,&army};
        army.mConstant.mIndex=1;
        enemy.mVariable.mPoint164={80,48};
        army.mVariable.mSets[ALLIANCE_Ally].Add(1);
        army.mVariable.mSets[ALLIANCE_Enemy].Add(0);
        army.mRecon=this;
        Init(sim,army);
        brain.mCommandSpending=&strategy;
        strategy.mTeam=&team;
        team.mLeader=t.Leader();
        team.mArmies.push_back(1);
        strategy.mClearExpansionPosition=Position(t.Target());
        strategy.mEvents->mEvents[ESKIRMISHEVENT_BaseDestroyed].push_back(&destroyed);
        strategy.mEvents->mEvents[ESKIRMISHEVENT_BaseMassExtractorsFull].push_back(&full);
        task.mTargetTicks=t.TargetCounter();
        task.mLeaderTicks=t.LeaderCounter();
        task.mThreatTicks=t.DangerCounter();
        for (U j=0;j<t.Scouts();++j)
            strategy.mScoutPoints.emplace_back().mPosition=Position(t.Position(j));
        for (U j=0;j<t.Bases();++j) {
            auto& s=*bases[j].mState;
            s.mBrain=s.mFactories->mBrain=&brain;
            s.mActive=t.Active(j);
            s.mMassBuilt=s.mMassAllied=1;
            s.mMassTarget=.5f;
            if (t.Deposit(j)) s.mMassPoints.push_back({{5,5,7,7},RESTYPE_Mass});
            bases[j].mPosition=Position(t.Position(j));
            strategy.mBases[keys[j]]=&bases[j];
        }
    }
    ~Native() override { army.mRecon=nullptr;brain.mCommandSpending=nullptr; }
    void Tick(U tick) {
        sim.mTick=int(tick);
        full.mTriggered=destroyed.mTriggered=false;
        Show(task.Execute());
        Show(task.mTargetTicks);Show(task.mLeaderTicks);Show(task.mThreatTicks);
        Show(team.mLeader);Show(team.mTarget);Show(team.mAlerts.size());
        Show(destroyed.mTriggered);Show(full.mTriggered);Show(rules.calls);
        auto& p=strategy.mClearExpansionPosition;
        Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
        for (auto& s:strategy.mScoutPoints) { Show(s.mRadar);Show(s.mSonar);Show(s.mLOS); }
        for (U j=0;j<3;++j) {
            auto pos=Position(t.Position(j));
            for (U flag:{1,2,8,3}) Show(strategy.LastSeen(pos,flag));
            pos.y+=1;
            Show(strategy.LastSeen(pos,1));
        }
        for (U j=0;j<t.Bases();++j) {
            auto& s=*bases[j].mState;
            Show(s.mActive);Show(s.mMassBuilt);Show(s.mMassAllied);
        }
    }
};
} // namespace skirmturn

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return skirmturn::Run<skirmturn::Native>(argc,argv);
}
