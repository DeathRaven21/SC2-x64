#include "platoon_cargo_host.h"
#include "platoon_flight_fixture.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/PlatoonTransportTask.h"

namespace flight {
using namespace aibrain64;
using pcargo::Vec;

struct Vehicle : pcargo::Carrier {
    Unit* cargo=nullptr;
    UnitSet Stored() const override {
        UnitSet result;
        if (cargo) result.Insert(cargo);
        return result;
    }
};

struct Native : pcargo::Native {
    Scenario q;
    Grids data;
    PathGrid region{32,32,{0,0},data.region},cost{32,32,{0,0},data.cost};
    PathGrids grids;
    AiMarkerUtility markers{&sim};
    AiSkirmishBase base;
    PlatoonTransportTask* task=nullptr;
    Vehicle vehicles[2];

    explicit Native(Scenario c) : pcargo::Native(c.Base()),q(c),data(c) {
        sim.mGraphs=&markers;markers.mGraphDistance=q.Weight();
        if (q.Graph()) {
            auto& graph=markers.mTrees["AirGraph"].mNodes;
            auto& a=graph["A"];auto& b=graph["B"];auto& z=graph["C"];
            a.mName="A";b.mName="B";z.mName="C";
            a.mPosition=Vec(q.Start());b.mPosition=Vec(q.Waypoint());z.mPosition=Vec(q.Goal());
            if (!q.Disconnected()) a.mAdjacent={"B"};
            b.mAdjacent={"C"};
        }
        sim.mPathGrids=&grids;
        terrain.SetWater(q.Water(),4.f);
        grids.regions.resize(8,&region);grids.costs.resize(8,&cost);
        game.army.SetStartPosition({q.Origin().x,q.Origin().z});
        base.mPosition=Vec(q.Home());
        if (!q.NoBase()) platoon.mSkirmishBase=&base;
        if (q.MissingPool()) pool.mUniqueName="Other";
        for (int i=0;i<N;++i) {
            auto& unit=units[i];
            unit.mVariable.mUnknown115=q.Dead(i);
            unit.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(q.Eligible(i)?-1:0);
            unit.mUnitVariable.mPathMove=EPathMoveType(q.Move(i));
            if (i>=3) {
                auto& carrier=vehicles[i-3];
                carrier.test=test;carrier.index=i;carrier.slots=q.Slots(i);
                unit.mTransport=&carrier;
            }
        }
        if (q.Kind()==18) types[0]->mTransport.mStorageSize=0;
        platoon.mFlag12F=q.Initial();
        platoon.mController=std::make_unique<RootPlatoonTask>(platoon);
    }
    void Begin() {
        {
            PlatoonTransportTask blank;
            Check(!blank.mPlatoon && !blank.mThread && blank.mTimeout==-1.f && !blank.mApproaching);
            blank.mPlatoon=&platoon;blank.mSaved12F=q.Initial();
        }
        task=new PlatoonTransportTask(*platoon.mController,Vec(q.Goal()),Vec(test.Base()));
        if (q.Kind()==19) task->mPhase=5;
        Trace();
    }
    void Trace() {
        Value(task->mPhase);Value(platoon.mController->mResult);
        Value(task->mApproaching);Value(task->mFlag65);Value(task->mLoading);Value(task->mFlying);
        Value(task->mSaved12F);Value(platoon.mFlag12F);Value(platoon.mFlag132);
        Value(Bits(task->mTimeout));Value(Bits(task->mElapsed));Value(Bits(markers.mGraphDistance));
        Value(U(task->mPassengers.mMembers.size()));
        for (auto p:{task->mGoal,task->mPickup,task->mBase}) {
            Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z));
        }
        Value(U(task->mCommands.size()));
        for (auto& c:task->mCommands) Value(c.Get()?c.Get()->mConstant.mId:0);
    }
    void Resolve() {
        Report();
        for (auto& queue:queues) queue.Clear();
        while (!db.mCommands.empty()) delete db.mCommands.begin()->second;
    }
    int Phase() const { return task->mPhase; }
    int Step() { int result=task->Execute();Value(result);Trace();return result; }
    void Reduce() { for (auto& vehicle:vehicles) vehicle.slots=1; }
    void Hold(bool active) { for (auto& vehicle:vehicles) vehicle.cargo=active?units:nullptr; }
    void Payload() { for (int i=0;i<3;++i) if (q.Loaded(i)) units[i].mUnitVariable.mUnknown20|=1<<14; }
    void Kill() { for (int i=0;i<3;++i) units[i].mVariable.mUnknown115=true; }
    void Close() {
        platoon.mController.reset();
        Value(platoon.mFlag12F);Value(platoon.mFlag132);
        platoon.mSkirmishBase=nullptr;
    }
};
} // namespace flight

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    Moho::MARKER_RegisterReflection();
    pcargo::Trace trace;
    return flight::Cases<flight::Native>(argc>1?std::atoi(argv[1]):384);
}
