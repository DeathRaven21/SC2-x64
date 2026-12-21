#include "platoon_order_host.h"
#include "gpg/Log.h"
#include "ai_occupancy.h"
#include "engineer_build_fixture.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiNavigator.h"
#include "../src/moho/AiTransportImpl.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/PlatoonEngineer.h"
#include "../src/moho/PlatoonTransportTask.h"
#include "../src/moho/PlatoonTeleport.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace engtest {
struct GameRules : porder::Rules {
    EntityCategory engineer,gates;
    EntityCategory ParseCategory(const char* key) override {
        if (!std::strcmp(key,"TRANSPORTATION -EXPERIMENTAL")) return carriers;
        Check(!std::strcmp(key,"TRANSPORTATION EXPERIMENTAL"));
        return {};
    }
    const EntityCategory& LookupCategory(const char* key) const override {
        if (!std::strcmp(key,"ENGINEER")) return engineer;
        if (!std::strcmp(key,"TELEPORTATION")) return gates;
        return porder::Rules::LookupCategory(key);
    }
};
struct Nav : CAiNavigatorImpl {
    gpg::Vector3 current{};
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    void AbortMove(bool b) override { Check(!b); }
    gpg::Vector3 CurrentGoal() const override { return current; }
};
struct Native : porder::Native {
    Case test;
    std::unique_ptr<CAiTransportImpl> carrier;
    CPlatoon pool;
    aiorders::Data board;
    buildcheck::World world;
    GameRules ruleset;
    RUnitBlueprint target{"build",&ruleset};
    RAiSkirmishArchetypeBlueprint plan{"plan",&ruleset};
    AiSkirmishStrategicManager strategy{game.self,sim,plan};
    AiSkirmishResourceManager local{sim};
    AiSkirmishBase base;
    RAiSkirmishEngineerBlueprint spec{"construct",&ruleset};
    AiSkirmishItem item;
    AiSkirmishGlobalUtility global{sim};
    AiConstructionUtility construction{sim};
    AiMarkerUtility markers{&sim};
    CEconomy economy;
    Nav nav;
    Unit& builder=units[0];
    PlatoonEngineerBuildTask* task=nullptr;
    static gpg::Vector3 Pos(Point p) { return {p.x,p.y,p.z}; }

    explicit Native(Case c) : porder::Native(Trial{11}),test(c),board(c.t) {
        c.Terrain(board);
        world.Begin(sim,target,board);
        sim.mTick=400;
        sim.mRules=&ruleset;
        sim.mGraphs=&markers;
        sim.mSkirmish=&global;
        sim.mConstruction=&construction;
        game.army.economy=&economy;
        game.self.mCommandSpending=&strategy;
        game.self.StartPositionQuery();
        ruleset.engineer.mSet.Add(32);
        ruleset.reply=c.Missing()?nullptr:&target;
        target.mBlueprintOrdinal=55;
        target.mEconomy.mMassValue=c.Mass();target.mEconomy.mEnergyValue=c.Energy();
        spec.mUnitToBuild=c.Building();spec.mBuildLocation=ESkirmishBuildLocationType(c.Location());
        spec.mCategoryCheckRadius=-1;spec.mNumThreatRings=0;spec.mBufferSize=0;
        item.mBlueprint=c.HasSpec()?&spec:nullptr;
        platoon.mItem=&item;platoon.mSkirmishBase=&base;platoon.mFlag132=true;
        base.mPosition={8,0,8};base.mResources=&local;
        base.mState->mRadius=c.Variant()%4==3?1:12;base.mState->mBrain=&game.self;
        construction.mTemplates[c.Building()]=&target;
        construction.mBuildingTypeToId.resize(3);
        construction.mBuildingTypeToId[c.Variant()%3][c.Building()]="build";
        markers.Add(MARKERTYPE_RallyPoint,{6,3,10},"rally");
        markers.Add(MARKERTYPE_NavalRallyPoint,{9,3,6},"water");
        if (c.HasPoint()) global.mDepositPoints.push_back(Pos(c.Goal()));
        types[0]->mBlueprintId=c.Faction();
        builder.mUnitVariable.mMovement=c.Amphibious()?RULEUMT_Amphibious:RULEUMT_Land;
        if (c.Path()) {
            auto& nodes=markers.mTrees[c.GraphName()].mNodes;
            auto& a=nodes["A"];auto& b=nodes["B"];auto& z=nodes["C"];
            a.mName="A";b.mName="B";z.mName="C";
            a.mPosition=Pos(c.Builder());b.mPosition=Pos(c.Middle());z.mPosition=Pos(c.Goal());
            a.mAdjacent={"B"};b.mAdjacent={"C"};b.mValue3C=c.Penalty();
        }
        if (c.Transit()) {
            pool.mSim=&sim;pool.mArmy=&game.army;pool.mUniqueName="ArmyPool";
            game.army.mPlatoons={&platoon,&pool};
            ruleset.carriers.mSet.Add(33);ruleset.gates.mSet.Add(33);
            types[0]->mTransport.mStorageSize=1;
            types[1]->mTransport.mStorageSlots=4;
            types[1]->mAI.mBeaconRange=200;
            units[1].mVariable.mUnknown115=false;
            carrier=std::make_unique<CAiTransportImpl>(units[1]);
            units[1].mTransport=carrier.get();
            pool.Assign(units[1],SQUADCLASS_Unassigned);
        }
        builder.mSkirmishBase=&base;
        item.mStarts=2;
        builder.mVariable.mTransform28.position=nav.current=Pos(c.Builder());
        builder.mVariable.mUnknown115=!c.Alive();
        builder.mSkirmishItem=c.Assigned()?&item:nullptr;
        builder.mNavigator=&nav;builder.mUnknown9AF=c.Reachable();
        auto& attr=builder.GetAttributes();
        attr.mCommandCaps=ERuleBPUnitCommandCaps(c.Order()?-1:0);
        for (auto r:{ECON_ENERGY,ECON_MASS}) {
            attr.mValues[21+r]=c.Scale(r);
            economy.mTotals.mValues[0][r]=c.Held(r);
            for (auto* m:{&local,strategy.mResources.get()}) {
                m->AddType(ESKIRMISHRES_Defense,r,.3f,-1.f);
                m->Credit(100.f,ESKIRMISHRES_Defense,r);
            }
        }
        auto& m=c.UseBase()?local:*strategy.mResources;
        m.Reserve(builder,c.Reserved(1),c.Reserved(0),ESKIRMISHRES_Defense);
        platoon.mController=std::make_unique<RootPlatoonTask>(platoon);
    }
    void Begin() {
        auto& root=*platoon.mController;
        root.mType=ESKIRMISHPLATOONTASK_EngineerBuild;
        Check(root.Execute()==0);
        task=dynamic_cast<PlatoonEngineerBuildTask*>(root.mThread->mTaskTop);
        Check(task && task->mParentResult==&root.mResult);
        if (test.Direct()) {
            task->mPhase=test.Kind()==11||test.Kind()==16?2:1;
            task->mBuilding="build";task->mSite=Pos(test.Goal());task->mPrevious=Pos(test.Builder());
            task->mAttempts=test.Kind()==17?2:0;
            if (test.Kind()==16) builder.mUnitVariable.mUnknown20|=32;
        }
        if (test.Kind()==12) task->mResult=EPlatoonResult(2);
        Trace();
    }
    int Phase() const { return task->mPhase; }
    void Trace() {
        Value(Phase());Value(task->mAttempts);Value(task->mResult);Value(platoon.mFlag132);
        Value(task->mBuilder.Get()!=nullptr);
        for (auto p:{task->mSite,task->mFacing,task->mPrevious}) {
            Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z));
        }
        std::printf("[%s][%s] ",task->mBuilding.c_str(),platoon.mTextD8.c_str());
        Value(game.self.mBuildSites.size());Value(item.mStarts);Value(builder.mSkirmishItem!=nullptr);
        for (auto* manager:{&local,strategy.mResources.get()})
            for (auto r:{ECON_ENERGY,ECON_MASS}) Value(Bits(manager->Reserved(builder,r)));
    }
    void Step() {
        Value(task->Execute());
        auto* child=task->mThread->mTaskTop;
        if (test.Transit() && child!=task) {
            if (test.Gate()) {
                auto* jump=dynamic_cast<PlatoonUseTeleportTask*>(child);
                Check(jump && jump->mGate.Get()==&units[1]);
                Value(0x905320);Value(jump->mSquad);
                for (float x:{jump->mGoal.x,jump->mGoal.y,jump->mGoal.z}) Value(Bits(x));
            } else {
                auto* travel=dynamic_cast<PlatoonTransportTask*>(child);
                Check(travel && travel->mPassengers.mMembers.size()==1);
                Value(0x904960);
                for (auto p:{travel->mGoal,travel->mBase})
                    for (float x:{p.x,p.y,p.z}) Value(Bits(x));
            }
            Value(child->Execute());
            Value(platoon.SquadOf(units[1]));
            units[1].mVariable.mUnknown115=true;
            task->RemoveTasksAbove();
        }
        Trace();
    }
    void Tick() { stage.Tick();Trace(); }
    void Shift() { nav.current=builder.mVariable.mTransform28.position={4,1,4}; }
    void Close() {
        platoon.mController.reset();
        game.self.mCommandSpending=nullptr;
        game.self.mBuildSites.clear();
        builder.mNavigator=nullptr;builder.mSkirmishBase=nullptr;builder.mSkirmishItem=nullptr;
        units[1].mTransport=nullptr;
        game.army.mPlatoons.clear();
        game.army.economy=nullptr;
    }
};
} // namespace engtest
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    struct Trace : gpg::LogTarget {
        void OnMessage(int,const std::string& s,const std::vector<std::string>&,int) override {
            std::puts(s.c_str());
        }
    } log;
    gpg::GetLogBuffer()->AddTarget(&log);
    int result=engtest::Cases<engtest::Native>(argc>1?std::atoi(argv[1]):256);
    gpg::GetLogBuffer()->RemoveTarget(&log);
    return result;
}
