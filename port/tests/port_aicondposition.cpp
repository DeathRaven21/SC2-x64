#include "skirm_grid_native.h"
#include "aicondposition_fixture.h"
#include "influence_host.h"
#include "../src/moho/GameSort.h"
#include "gpg/Log.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace aicondposition {
using namespace Moho;
struct Logger final : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};
struct Rules : aiplacement::Data {
    U parsed=0;
    EntityCategory ParseCategory(const char* text) override {
        if (std::strcmp(text,"STRUCTURE")) std::abort();
        ++parsed;
        return structures;
    }
    const EntityCategory& LookupCategory(const char* text) const override {
        if (!std::strcmp(text,"TRANSPORTATION")) return structures;
        return Data::LookupCategory(text);
    }
};

struct Native : skirmgrid::Native {
    Rules catalog;
    AiMarkerUtility markers{&sim};
    AiConstructionUtility construction{sim};
    RAiSkirmishArchetypeBlueprint plan{"plan",&catalog};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    AiSkirmishDefensivePoint points[maxPoints];
    RAiSkirmishEngineerBlueprint item{"worker",&catalog};
    RAiSkirmishItemBlueprint other{"other",&catalog};
    AiSkirmishConditionStatus status;
    CPlatoon pool;
    CSquad* transports=new CSquad;
    influence::Map influence;
    Native() {
        catalog.structures.mHelper.mRules=&catalog;
        catalog.structures.mSet.Add(32);
        catalog.reply=&target;
        sim.mRules=&catalog;
        sim.mArmies.resize(6);
        STIMap map{128,128};
        sim.mMap=&map;
        influence.Init(sim,game.army);
        sim.mMap=nullptr;
        sim.mGraphs=&markers;
        sim.mConstruction=&construction;
        construction.mTemplates["factory"]=&target;
        markers.Add(MARKERTYPE_NavalArea,{6,1,6},"sea");
        markers.Add(MARKERTYPE_NavalArea,{11,2,8},"bay");
        strategy.mBases["base"]=&base;
        game.self.mCommandSpending=&strategy;
        game.self.StartPositionQuery();
        item.mUnitToBuild="factory";
        item.mCategoryCheck="STRUCTURE";
        item.mThreatType=THREATTYPE_Overall;
        status.mBase="base";
        pool.mUniqueName="ArmyPool";
        pool.mSquads.resize(1,transports);
    }
    ~Native() {
        game.army.mInfluenceMap=nullptr;
        game.self.mCommandSpending=nullptr;
        sim.mRules=&data;
    }
    void Prepare(Trial t) {
        influence.ScoresAt(0,1).observed[0]=std::int16_t(t.threat());
        sim.mTick=int(t.tick());
        catalog.parsed=0;
        auto& army=game.army;
        army.mVariable.mUnknown16C=t.rush();
        army.mVariable.mUnknown170=t.radius();
        army.SetStartPosition({7,6});
        army.mPlatoons.clear();
        if (t.pool()) army.mPlatoons.push_back(&pool);
        transports->mMembers.resize(0,nullptr);
        if (t.transport()) transports->Insert(&units[1]);
        auto& builder=builders[0];
        builder.mVariable.mUnknown115=!t.live();
        builder.mUnitVariable.mPathMove=EPathMoveType(t.moveType());
        item.mBuildLocation=ESkirmishBuildLocationType(t.location());
        item.mBuildRelative=ESkirmishBuildRelativeType(t.relative());
        item.mThreatCheckType=ESkirmishThreatCheckType(t.i%2);
        item.mNumJumps=t.jump();
        item.mJumpSize=t.step();
        item.mBufferSize=t.i%3;
        item.mNumThreatRings=t.rings();
        item.mThreatMinimum=t.minThreat();
        item.mThreatMaximum=t.maxThreat();
        item.mCategoryCheckRadius=t.category();
        item.mCategoryCheckMinimum=t.minCount();
        item.mCategoryCheckMaximum=t.maxCount();
        item.mAlliance=ALLIANCE_Enemy;
        item.mUnitIds.clear();
        if (t.checkWalls()) item.mUnitIds={"wall","extra"};
        item.mUnitIdsMinimumCount=t.i%2;
        item.mUnitIdsMaximumCount=t.i%4;
        status.mItem=t.allowItem() ? &item:&other;
        strategy.mDefensivePoints.clear();
        for (U j=0;j<t.count();++j) {
            auto& p=points[j];
            p.mPosition=t.point(j);
            p.mOccupied=t.occupied(j);
            p.mDefenses["wall"]=int(t.walls(j));
            p.mPositionSlots.clear();
            strategy.mDefensivePoints.push_back(&p);
        }
    }
    V Build(Trial t) { return base.FindBuildPosition(builders[0],item,t.origin()); }
    V Defense(Trial t) { return strategy.FindDefensePosition(item,t.origin()); }
    bool Evaluate(Trial t,U kind) {
        status.mType=status.mSpec.mConditionType=ESkirmishConditionType(kind);
        return status.Evaluate(game.self,t.builder() ? builders:nullptr);
    }
    void Trace() {
        auto& query=*game.self.mSkirmish->mPositionQuery;
        std::printf(" %u.%u.%u.%u",U(query.mCandidates.size()),U(query.mFilters.size()),
                    U(utility->mPositions.size()),catalog.parsed);
        skirmgrid::Points(query.mCandidates.data(),U(query.mCandidates.size()));
    }
    void ShowOrder() {
        U hash=0;
        for (auto* p:strategy.mDefensivePoints) hash=hash*173u+U(p-points)+1000u*U(p->mPositionSlots.size());
        std::printf(" %08x",hash);
    }
    void End(Trial t) {
        ShowOrder();
        if (t.count()>32) {
            auto& a=strategy.mDefensivePoints;
            auto distance=[p=t.origin()](auto* point) {
                float x=point->mPosition.x-p.x,z=point->mPosition.z-p.z;
                return x*x+z*z;
            };
            GameSort(a.begin(),a.end(),0,[&](auto* x,auto* y) { return distance(x)<distance(y); });
            ShowOrder();
        }
    }
};
}
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    aicondposition::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    return aicondposition::Cases<aicondposition::Native>(argc,argv);
}
