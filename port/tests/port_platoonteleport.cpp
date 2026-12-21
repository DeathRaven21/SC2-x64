#include "platoon_order_host.h"
#include "platoon_teleport_fixture.h"
#include "../src/moho/AiTransport.h"
#include "../src/moho/CommandPath.h"
#include "../src/moho/PlatoonTeleport.h"

namespace teleporter {
using namespace aibrain64;
using Vec=gpg::Vector3;
Vec Position(Point p) { return {p.x,p.y,p.z}; }
struct Catalog : porder::Rules {
    EntityCategory gates;
    const EntityCategory& LookupCategory(const char* name) const override {
        return !std::strcmp(name,"TELEPORTATION")?gates:Rules::LookupCategory(name);
    }
};
struct Carrier final : IAiTransport {
    bool allow=true;
    bool IsTeleporter() const override { return true; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool) override { return {}; }
    bool CanLoad(const RUnitBlueprint*) const override { return allow; }
    bool CanLoadUnit(Unit*) override { return allow; }
    bool Teleport(Vec) override { return true; }
    void ResetPickup() override {}
};

struct Native : porder::Native {
    Case test;
    Catalog rules;
    Carrier carrier;
    Cells cells;
    CPlatoon pool;
    PathGrid region{32,32,{0,0},cells.region},cost{32,32,{0,0},cells.cost};
    PathGrids paths;
    Unit& gate=units[1];
    PlatoonUseTeleportTask* task=nullptr;
    explicit Native(Case q) : porder::Native(Trial{11}),test(q),cells(q) {
        Run(game.vm,script);
        paths.regions={&region,&region};paths.costs={&cost,&cost};
        sim.mPathGrids=&paths;
        sim.mRules=&rules;sim.mTick=400;
        if (!q.Absent()) rules.gates.mSet.Add(33);
        pool.mSim=&sim;pool.mArmy=&game.army;pool.mUniqueName="ArmyPool";
        game.army.mPlatoons={&platoon,&pool};
        for (int i=0;i<N;++i) {
            auto& u=units[i];
            u.mVariable.mTransform28.position=Position(q.UnitPos(i));
            u.mVariable.mUnknown115=q.Dead(i);
            u.mUnitVariable.mPathMove=EPathMoveType(q.Type(i));
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(q.NoOrders()?0:-1);
            if (q.Extra() && i>=2) platoon.Assign(u,ESquadClass(i-1));
        }
        Check(gate.CScriptObject::Attach(Global(game.L,"gate")));
        carrier.allow=q.CanLoad();
        if (!q.MissingCarrier()) gate.mTransport=&carrier;
        types[1]->mAI.mBeaconRange=256.f;
        types[1]->mGeneral.mTeleportCooldown=q.Cooldown();
        pool.Assign(gate,SQUADCLASS_Unassigned);
        platoon.mFlag12F=q.Initial();
        platoon.mController=std::make_unique<RootPlatoonTask>(platoon);
    }
    void Begin() {
        {
            PlatoonUseTeleportTask blank;
            Check(!blank.mThread && !blank.mPlatoon && !blank.mGate.Get());
            blank.mPlatoon=&platoon;blank.mSaved12F=test.Initial();
        }
        task=new PlatoonUseTeleportTask(*platoon.mController,Position(test.Goal()),ESquadClass(test.Squad()));
        task->mPhase=test.Phase();
        Trace();
    }
    void Trace() {
        Value(task->mPhase);Value(task->mGate.Get()==&gate);
        Value(task->mSaved12F);Value(task->mApproaching);Value(task->mLoading);
        Value(platoon.mFlag12F);Value(platoon.SquadOf(gate));
        Value(U(task->mCommands.size()));
        for (auto& c:task->mCommands) Value(c.Get()->mConstant.mId);
        auto p=PlatoonPosition(platoon);
        Value(PlatoonPathMove(platoon));
        Value(Bits(p.x));Value(Bits(p.y));Value(Bits(p.z));
    }
    int Phase() const { return task->mPhase; }
    int Step() { int n=task->Execute();Value(n);Trace();return n; }
    void Kill() { gate.mVariable.mUnknown115=true; }
    void Advance() { units[0].mVariable.mTransform28.position={21,1,6}; }
    void Release() {
        platoon.mController->RemoveTasksAbove();
        Value(platoon.mFlag12F);
        Value(U(game.army.mPlatoons.size()));
        if (game.army.mPlatoons.size()==2) return;
        auto& reset=*game.army.mPlatoons.back();
        Value(reset.SquadOf(gate));Value(reset.TaskType());
        auto& root=*reset.mController;
        Value(root.Execute());
        auto* child=dynamic_cast<PlatoonTeleporterResetTask*>(root.mThread->mTaskTop);
        Check(child && child->mGate.Get()==&gate);
        gate.mUnitVariable.mUnknown04[4]=test.LastTick();
        Value(child->Execute());
        if (reset.Contains(gate)) {
            sim.mTick=1200;
            Value(child->Execute());
        }
        Value(reset.Contains(gate));Value(pool.Contains(gate));
        game.army.Disband(reset);
    }
    void Close() {
        platoon.mController.reset();
        game.army.mPlatoons.clear();
        gate.mTransport=nullptr;
    }
};
} // namespace teleporter

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    {
        Moho::PlatoonTeleporterResetTask blank;
        aibrain64::Check(!blank.mThread && !blank.mPlatoon && !blank.mGate.Get());
    }
    // A controller discarded in the middle of army teardown must not
    // re-enter the retiring list of platoons or claim the gate a second time.
    {
        using namespace Moho;
        teleporter::Native d({0});
        auto owner=std::make_unique<CPlatoon>();
        owner->mArmy=&d.game.army;owner->mSim=&d.sim;
        owner->mController=std::make_unique<RootPlatoonTask>(*owner);
        auto* task=new PlatoonUseTeleportTask(*owner->mController,{},SQUADCLASS_Support);
        aibrain64::Check(task->mGate.Get()==&d.gate);
        owner.reset();
        aibrain64::Check(d.game.army.mPlatoons.size()==2 && d.pool.Contains(d.gate));
        d.Close();
    }
    return teleporter::Cases<teleporter::Native>(argc>1?std::atoi(argv[1]):384);
}
