#pragma once
#include "cmdr_native.h"
#include "attack_path_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/ReconBlip.h"

namespace attackPath {
using namespace aibrain64;
using cmdr::Vec;
struct Native : cmdr::Native {
    Case scene;
    std::unique_ptr<CAiTransportImpl> transport;
    CPlatoon pool;
    HeightMap elevation{width,width};
    STIMap map{elevation};
    MapData grids;
    PathGrid region{width,width,{0,0},grids.region},cost{width,width,{0,0},grids.cost};
    PathGrids paths;
    AiMarkerUtility utility{&sim};
    AiSkirmishTeamManager team;
    CInfluenceMap influence;
    SpatialDB spatial{width,width};
    gpg::BitArray2D mask{width,width};
    BuildOccupancy space{map,mask,mask,&spatial};
    CAiReconDBImpl recon;
    ReconBlip blip;
    std::unique_ptr<SpatialEntry> entry;
    explicit Native(Case t) : cmdr::Native({4}),scene(t) {
        grids.Fill(t,elevation.Data());
        map.SetWater(true,4.f);
        sim.mMap=&map;sim.mWaterChecks=true;sim.mOccupancy=&space;
        sim.mArmies={nullptr,&game.enemy,&game.army};
        game.army.mVariable.mSets[2].Add(0);
        game.army.mVariable.mSets[2].Add(1);
        game.army.mRecon=&recon;
        game.enemy.mConstant.mIndex=1;
        game.self.mCurrentEnemy=t.Enemy()?&game.enemy:nullptr;
        game.self.SetVictoryCondition(t.Victory());
        sim.mGraphs=&utility;utility.mGraphDistance=graphWeight;
        if (t.Graph()) {
            auto& nodes=utility.mTrees[t.GraphName()].mNodes;
            auto& a=nodes["A"];auto& b=nodes["B"];auto& c=nodes["C"];
            a.mName="A";b.mName="B";c.mName="C";
            a.mPosition=Vec(firstNode);b.mPosition=Vec(middle);c.mPosition=Vec(lastNode);
            a.mAdjacent={"B"};b.mAdjacent={"C"};
        }
        paths.regions.resize(8,&region);paths.costs.resize(8,&cost);
        sim.mPathGrids=&paths;
        strategy.mTeam=&team;
        strategy.mClearExpansionPosition=Vec(t.Expansion());
        strategy.mAttackOrigin={1,2,3};
        strategy.mAttackTargets.push_back({{4,5,6},7,8,9});
        for (int j=0;j<t.Marks();++j) utility.Add(EMarkerType(t.Kind(j)),Vec(t.Mark(j)),"spot");
        for (int j=0;j<t.Alerts();++j)
            team.mAlerts.push_back({t.Source(j),Vec(t.Mark(j)),t.Expiry(j),t.Priority(j),t.Magnitude(j),t.AntiAir(j)});
        actor.mVariable.mTransform28.position=Vec(start);
        actor.mUnitVariable.mMovement=ERuleBPUnitMovementType(t.Movement());
        actor.mUnitVariable.mPathMove=EPathMoveType(t.Path());
        types[0]->mDefense.mAirThreatLevel=t.Air();
        types[0]->mDefense.mSurfaceThreatLevel=t.Land();
        types[0]->mAI.mGuardScanRadius=t.Guard();
        types[0]->mTransport.mStorageSize=-1;
        if (t.AvailableCarrier()) {
            types[0]->mTransport.mStorageSize=1;
            types[4]->mTransport.mStorageSlots=2;
            auto& ferry=units[4];
            ferry.mVariable.mUnknown115=false;
            transport=std::make_unique<CAiTransportImpl>(ferry);
            ferry.mTransport=transport.get();
            catalog.carriers.mSet.Add(36);
            pool.mSim=&sim;pool.mArmy=&game.army;pool.mUniqueName="ArmyPool";
            pool.Assign(ferry,SQUADCLASS_Unassigned);
            game.army.mPlatoons={&platoon,&pool};
        }
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        for (int i=0;i<16;++i) for (int a=0;a<2;++a)
            for (int k=0;k<10;++k) influence.mCells[i].mObserved[a].mValues[k]=t.Score(i,a,k);
        if (t.EnemyCommander()) {
            auto& enemy=units[1];
            enemy.mArmy=&game.enemy;
            enemy.mVariable.mUnknown115=false;
            enemy.mVariable.mLayer=LAYER_Land;
            enemy.mVariable.mTransform28.position=Vec(goal);
            catalog.empty.mSet.Add(33);
            recon.mBlips.emplace(2,&blip);
            entry=std::make_unique<SpatialEntry>(spatial,0x100,&enemy);
            entry->Update({{goal.x-.25f,goal.y-.25f,goal.z-.25f},{goal.x+.25f,goal.y+.25f,goal.z+.25f}});
        }
    }
    ~Native() { game.army.mPlatoons.clear();units[4].mTransport=nullptr; }
    static void Show(const gpg::Vector3& v) {
        Value(Bits(v.x));Value(Bits(v.y));Value(Bits(v.z));
    }
    void Compare() {
        std::vector<gpg::Vector3> path{{-1,-2,-3}};
        strategy.AttackRoute(platoon,path);
        Value(path.size());
        for (auto p:path) Show(p);
        Value(Bits(utility.mGraphDistance));
        if (scene.Graph()) for (auto& pair:utility.mTrees.at(scene.GraphName()).mNodes) {
            auto& node=pair.second;
            Value(Bits(node.mValue44));Value(Bits(node.mValue48));Value(node.mFlag4C);
        }
        Value(team.mAlerts.size());
        Show(strategy.mAttackOrigin);
        Value(strategy.mAttackTargets.size());
        for (auto t:strategy.mAttackTargets) {
            Show(t.position);
            Value(Bits(t.priority));Value(Bits(t.distance));Value(Bits(t.threat));
        }
        Close();
    }
};
} // namespace attackPath
