#include "ai_brain_lua.h"
#include "influence_host.h"
#include "skirmboot_fixture.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "gpg/Log.h"
#include <windows.h>

namespace skirmboot {
using namespace aibrain64;
struct Trace : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Data : Catalog {
    BlueprintIndex<RUnitBlueprint> units;
    RAiSkirmishArchetypeBlueprint plan{"plan/ai",this};
    BlueprintIndex<RAiSkirmishResponseBlueprint> responses;
    const BlueprintIndex<RUnitBlueprint>* Units() const override { return &units; }
    const BlueprintIndex<RAiSkirmishResponseBlueprint>* SkirmishResponses() const override { return &responses; }
    RAiSkirmishArchetypeBlueprint* FindSkirmishArchetype(const RResId& id) override {
        std::printf("lookup(%s) ",id.mName.c_str());
        return &plan;
    }
};
struct Recon : CAiReconDBImpl {
    bool fog=false;
    using CAiReconDBImpl::Visibility;
    unsigned Visibility(gpg::Vector3,U mask) const override { return mask; }
    bool FogOfWar() const override { return fog; }
};
struct Member : SimArmy {
    Sim* sim=nullptr;
    Recon recon;
    CEconomy econ;
    std::unique_ptr<CAiBrain> brain;
    Sim* GetSim() const override { return sim; }
    CAiBrain* GetBrain() const override { return brain.get(); }
    CArmyStats* GetStats() override { return nullptr; }
    CEconomy* GetEconomy() override { return &econ; }
};
struct Native : Host {
    Trial t;
    LuaInitGroups groups;
    AiBrainLuaBindings bindings{groups,*this};
    ScriptState vm;
    Data data;
    std::unique_ptr<RAiSkirmishResponseBlueprint> specs[4];
    EntityDB db;
    HeightMap heights{side,side};
    STIMap terrain{heights};
    AiMarkerUtility graphs{&sim};
    CSimResources resources;
    AiConstructionUtility construction{sim};
    std::unique_ptr<AiSkirmishGlobalUtility> global;
    influence::Map maps[2];
    Member members[3];
    explicit Native(Trial test) : t(test) {
        gpg::SER_RunHelpers();
        auto* L=vm.Get();
        groups.sim.Apply(L);
        lua_settop(L,0);
        aibrain64::Run(vm,init);
        Terrain(heights.Data());
        terrain.SetWater(t.Water(),7.f);
        sim.mMap=&terrain;
        sim.mEntities=&db;
        sim.mLua=L;
        sim.mResources=&resources;
        sim.mGraphs=&graphs;
        sim.mConstruction=&construction;
        sim.mRules=&data;
        for (U k=0;k<10;++k) for (U n=0;n<t.Count(k);++n)
            graphs.Add(EMarkerType(k),Position(t.Marker(k,n)),"spot");
        for (U k=0;k<t.Groups();++k) data.plan.mArchetypeResponseGroups.push_back(names[k]);
        for (auto e:items)
            data.plan.mEconomyPlan.push_back({ESkirmishResourceType(e.key),e.cap,e.percent,e.energyCap,e.energy});
        for (U i=0;i<4;++i) {
            std::string id=std::to_string(3-i);
            auto p=std::make_unique<RAiSkirmishResponseBlueprint>(id,&data);
            p->mResponseGroups.assign(replies[i],replies[i]+2);
            data.responses[id]=p.get();
            specs[i]=std::move(p);
        }
        for (U j=0;j<3;++j) {
            auto& a=members[j];
            sim.mArmies.push_back(&a);
            a.sim=&sim;
            a.mConstant.mIndex=j;
            a.mVariable.mPersonality="AI";
            a.mVariable.mPoint164={float(j*24),float(j*16)};
            a.recon.fog=t.Fog(j);
            a.mRecon=&a.recon;
            a.econ.mTotals.mValues[0]={t.Energy(j),t.Mass(j),0};
            for (U k=0;k<3;++k) if (k!=j)
                a.mVariable.mSets[t.Allied() && j<2 && k<2 ? ALLIANCE_Ally:ALLIANCE_Enemy].Add(k);
        }
        for (U j=0;j<2;++j) {
            auto& a=members[j];
            maps[j].Init(sim,a);
            a.brain=std::make_unique<CAiBrain>(a);
            a.brain->SetSkirmishOwner(global);
        }
        lua_settop(L,0);
    }
    void Counts() {
        Show(TaskInstanceCount());Show(TaskThreadInstanceCount());Show(CScriptObject::InstanceCount());
    }
    void Start(U j) {
        auto& b=*members[j].brain;
        auto* L=vm.Get();
        Check(b.Table().Push());lua_setglobal(L,"brain");
        aibrain64::Run(vm,"begin()");
        auto* m=b.GetStrategicManager();
        Check(m && m->mBrain==&b && m->mArchetype==&data.plan && b.mSkirmish->mPositionQuery);
        Check(m->mTeam && m->mEvents->mThread && global && sim.mSkirmish==global.get());
        auto* task=static_cast<CTask*>(m);
        Check(task->mThread && task->mThread->mTaskTop==task && !task->mOwned);
        Check(task->mThread->mStage==b.mTaskStages[4]);
        Check(m->mEvents->mThread->mStage==b.mTaskStages[4] && !m->mEvents->mOwned);
        Check(m->mEvents->mThread->mTaskTop==m->mEvents.get());
        Check(dynamic_cast<AiSkirmishStrategicManager*>(task)==m);
        Check(m->GetDerivedObjectRef().mObj==m && m->Table().State()==L);
        Show(global->mActive);Show(global->mFogOfWar);Show(construction.mInitialized);
        Show(m->mTeam->mLeader);
        for (auto id:m->mTeam->mArmies) Show(id);
        Show(m->mDefensivePoints.size());
        for (auto* p:m->mDefensivePoints) {
            Show(Bits(p->mPosition.x));Show(Bits(p->mPosition.y));Show(Bits(p->mPosition.z));
        }
        for (U i=0;i<3;++i) {
            U k=0;
            for (auto* p:m->mDefensivePoints) p->mOccupied=i && (++k+t.i)%i==0;
            auto out=m->NearestOccupiedDefense({8,-200,26});
            Show(Bits(out.x));Show(Bits(out.y));Show(Bits(out.z));
        }
        Show(m->TargetPreference());
        Show(m->mScoutPoints.size());
        for (auto& p:m->mScoutPoints) {
            Show(Bits(p.mPosition.x));Show(Bits(p.mPosition.y));Show(Bits(p.mPosition.z));
            Check(!p.mRadar && !p.mSonar && !p.mLOS);
        }
        Show(m->mEvents->mResponses.size());
        for (auto& res:m->mEvents->mResponses)
            for (U i=0;i<4;++i) if (res->mBlueprint==specs[i].get()) Show(i);
        for (U i=0;i<4;++i) for (U k=0;k<3;++k) Show(maps[j].ScoresAt(i,k).assigned[9]);
        for (auto r:{ECON_ENERGY,ECON_MASS}) for (U k:{0,3,8})
            Show(Bits(m->mResources->Stored(ESkirmishResourceType(k),r)));
        std::printf("%s ",Result(vm).c_str());
        Counts();
    }
    void Compare() {
        Show(members[0].brain->GetStrategicManager()->mTeam==members[1].brain->GetStrategicManager()->mTeam);
    }
    void Close(U j) {
        auto& b=members[j].brain;
        if ((t.i+j)%3==0) {
            auto* manager=b->GetStrategicManager();
            auto* actor=manager->mThread;
            auto* events=manager->mEvents->mThread;
            b->mSkirmish->mStrategic.reset();
            Check(!actor->mTaskTop && !events->mTaskTop);
            b->mCommandSpending=nullptr;
        }
        b.reset();
        Counts();
    }
    void Finish(U j) {
        auto& b=*members[j].brain;
        sim.mTick=10+j;
        b.mTaskStages[4]->Tick();
        auto* m=b.GetStrategicManager();
        Show(m->mTeam->mLeader);
        for (auto& s:m->mScoutPoints) { Show(s.mRadar);Show(s.mSonar);Show(s.mLOS); }
    }
    void End() {
        global->Activate();global->DisableFogOfWar();
        Check(global->mActive && !global->mFogOfWar);
        sim.mSkirmish=nullptr;
        global.reset();
        Check(db.mEntitySets.Empty());
    }
};
} // namespace skirmboot

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::CAiPersonality::RegisterReflection();
    {
        Moho::AiSkirmishStrategicManager empty;
        aibrain64::Check(!empty.mThread && !empty.mOwned && !empty.mEvents && !empty.mResources &&
                         !empty.mTeam && empty.mBases.empty() && empty.mSharedInstances.empty() &&
                         empty.mFlags.empty() && !empty.mTargetTicks && !empty.mLeaderTicks &&
                         !empty.mThreatTicks && empty.mDifficulty==2 && empty.mNeedRadar &&
                         !empty.mUnknownEC && !empty.mUseAlternateBehaviors);
    }
    {
        using Team=Moho::AiSkirmishTeamManager;
        auto owner=std::make_shared<Team>();
        std::weak_ptr<Team> observer=owner;
        aibrain64::Check(!std::get_deleter<std::default_delete<Team>>(owner) && owner.use_count()==1);
        owner.reset();
        aibrain64::Check(observer.expired());
    }
    Moho::AiSkirmishTeamManager team;
    aibrain64::Check(team.mLeader==~0u && team.mTarget==~0u && team.mArmies.empty() &&
                     team.mTargets.empty() && team.mAlerts.empty());
    skirmboot::Trace output;
    gpg::GetLogBuffer()->AddTarget(&output);
    int ret=skirmboot::Run<skirmboot::Native>(argc,argv);
    gpg::GetLogBuffer()->RemoveTarget(&output);
    return ret;
}
