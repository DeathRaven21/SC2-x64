#pragma once
#include "ai_brain_lua.h"
#include "skirmclear_fixture.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/STIMap.h"
#include <windows.h>

namespace expansion {
using namespace aibrain64;
inline gpg::Vector3 V(Point p) { return {p.x,p.y,p.z}; }
inline void Print(gpg::Vector3 p) { Show({p.x,p.y,p.z}); }
struct Data : Catalog {
    EntityCategory empty;
    const EntityCategory& LookupCategory(const char* name) const override {
        Check(!std::strcmp(name,"MASSEXTRACTION") || !std::strcmp(name,"TRANSPORTATION"));
        return empty;
    }
};
struct Native : Host {
    Vm game{*this};
    Data data;
    CAiBrain third;
    Army ally{third,&sim};
    CSimResources deposits;
    AiMarkerUtility markers{&sim};
    CTaskStage stage;
    STIMap terrain{side,side};
    CInfluenceMap threat;
    std::uint8_t cells[side*side]{};
    PathGrid grid{side,side,{},cells};
    PathGrids paths;
    RAiSkirmishArchetypeBlueprint plan{"plan",&data};
    AiSkirmishTeamManager team;
    AiSkirmishBase otherBases[2];
    AiSkirmishStrategicManager first{game.other,sim,plan},second{third,sim,plan};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    AiSkirmishBase* our[3]{};
    RAiSkirmishResponseBlueprint spec{"response",&data};
    AiSkirmishResponse action;
    explicit Native(Trial t) {
        game.Initialize("brain={} other={}");
        sim.mLua=game.L;
        sim.mRules=&data;
        sim.mResources=&deposits;
        sim.mGraphs=&markers;
        sim.mMap=&terrain;
        sim.mArmies={&game.army,&game.enemy,&ally};
        sim.mPathGrids=&paths;
        paths.regions.assign(6,&grid);
        game.self.mCommandSpending=&strategy;
        game.self.mTaskStages[4]=&stage;
        strategy.mTeam=&team;
        strategy.mClearExpansionPosition=V(previous);
        plan.mExpansionRange=t.Range();
        for (U j=0;j<3;++j) {
            Point s=t.Start(j);
            auto& army=*sim.mArmies[j];
            army.mVariable.mPoint164={s.x,s.z};
            army.mVariable.mUnknown160=t.Dead(j);
            if (j<t.TeamCount()) team.mArmies.push_back(j);
        }
        for (U j=0;j<2;++j) {
            auto& mgr=j ? second:first;
            if (t.Brain(j)) mgr.mBrain->mCommandSpending=&mgr;
            mgr.mBases["peer"]=otherBases+j;
            otherBases[j].mPosition=V(peers[j]);
            otherBases[j].mState->mActive=t.PeerActive(j);
        }
        for (U j=0;j<3;++j) {
            our[j]=strategy.AddBase(names[j],V(own[j]),85);
            our[j]->mState->mActive=t.Active(j);
        }
        for (U j=0;j<t.Ore();++j) {
            auto d=ore[j];
            deposits.Deposits().push_back({{d.x,d.z,d.x1,d.z1},EResourceType(d.type)});
        }
        threat=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&threat;
        for (U j=0;j<threat.mCells.size();++j)
            threat.mCells[j].mObserved[2].mValues[0]=short(t.Score(j));
        action.mBrain=&game.self;
        action.mBlueprint=&spec;
    }
    ~Native() {
        strategy.mBases.clear();
        strategy.mOwnedBases.clear();
        stage.DestroyThreads();
        game.self.mTaskStages[4]=nullptr;
        game.self.mCommandSpending=game.other.mCommandSpending=third.mCommandSpending=nullptr;
        game.army.mInfluenceMap=nullptr;
    }
    void Nearest(Point p) {
        Value(strategy.StartOccupied(V(p)));
        auto* n=strategy.NearestActive(V(p));
        auto* a=team.TeammateNearest(game.army,V(p));
        for (U j=0;j<3;++j) if (n==our[j]) Value(j+1);
        Value(a==otherBases ? 4:a==otherBases+1 ? 5:0);
    }
    void Mark(U kind,Point p) { markers.Add(EMarkerType(kind),V(p),"point"); }
    void Markers() {
        auto out=strategy.ExpansionMarkers();
        Value(out.size());
        for (auto p:out) Print(p);
    }
    void Sort(const std::vector<Point>& points,bool weighted,int budget) {
        std::vector<gpg::Vector3> v;
        for (auto p:points) v.push_back(V(p));
        strategy.SortExpansionMarkers(v,weighted,budget);
        for (auto p:v) Print(p);
    }
    void Clear() {
        spec.mResponseType=ESKIRMISHRESPONSE_ClearResourceExpansionBase;
        action.Apply();
        Print(strategy.mClearExpansionPosition);
    }
};
} // namespace expansion
