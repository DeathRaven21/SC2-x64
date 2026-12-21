#include "cmdteleport_native.h"
#include "cmdcalltele_fixture.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandCallTeleport.h"

namespace cmdcalltele {
using namespace Moho;
struct CategoryRules : cmdteleport::Rules {
    EntityCategory category,empty;
    bool valid=false;
    CategoryRules() { category.mSet.Add(0); }
    const EntityCategory& LookupCategory(const char* name) const override {
        return valid && !std::strcmp(name,"TELEPORTATION") ? category:empty;
    }
};
struct Carrier : IAiTransport,Events {
    Unit* passenger=nullptr;
    bool IsTeleporter() const override { return true; }
    bool IsTerminus() const override { return false; }
    UnitSet GetCargo(bool) override { return {}; }
    bool CanLoad(const RUnitBlueprint*) const override { return false; }
    void ResetPickup() override { std::abort(); }
    bool Teleport(gpg::Vector3) override { std::abort(); }
    bool HasPending(Unit* u) const override { Check(u==passenger);Show(0x40);return false; }
    void RemovePending(Unit* u,bool all) override { Check(u==passenger && all);Show(0x18); }
    void RemoveWaiting(Unit* u) override { Check(u==passenger);Show(0xa0); }
    bool BeaconIdle() const override { Show(0xc4);return idle; }
    gpg::Vector3 BeaconPosition() override { gpg::Vector3 p;Point(p.x,p.y,p.z);return p; }
};
struct Native : cmdteleport::Native {
    CategoryRules cats;
    Carrier events;
    gpg::BitArray2D bits{16,16};
    BuildOccupancy occupancy{map,bits,bits,nullptr,&bits};
    CUnitCommandQueue queue;
    CUnitCommand other;
    CUnitCallTeleport* task=nullptr;
    void Begin(const Scene& d) {
        Prepare(d);
        auto& u=w->unit;auto& v=w->other;
        cats.valid=d.valid;w->sim.mRules=&cats;w->sim.mOccupancy=&occupancy;
        events.Setup(d);events.passenger=&u;
        BuildOccupancy::Fill(bits,{0,0,16,16},false);
        bp.mAir.mCanFly=true;bp.mBlueprintOrdinal=0;bp.mTransport.mStorageRange=d.radius;
        bp.mFootprint.mSizeX=bp.mFootprint.mSizeZ=2;
        u.mNavigationAgent=nullptr;
        v.mTransport=&events;v.mCommandQueue=&queue;
        queue.mCommands.emplace_back(d.otherCommand?&other:&w->cmd);
        v.mVariable.mTransform28.position={2+d.distance,3,3};
        v.mUnitMotion=d.mobile?&w->motion:nullptr;
        v.mUnitVariable.mUnknown20=d.loading?0x100:0;
        if (d.kind==1) Kill();
        if (d.kind==6) KillPassenger();
    }
    bool Create(const Scene& d) {
        task=d.kind==0 ? CreateCallTeleport(w->parent,nullptr):
            static_cast<CUnitCallTeleport*>(CallTeleport(w->parent,w->other));
        Show(task!=nullptr);
        if (!task) return false;
        Check(task->mCarrier.Get()==&w->other && task->mResultOut==&w->parent.mResult);
        Show(task->mDuration);Snapshot();
        return true;
    }
    int State() { return task->mUnknown24; }
    void Unknown() { task->mUnknown24=7; }
    void KillPassenger() { w->unit.mVariable.mUnknown115=true; }
    void UnitState() {
        auto& u=w->unit;
        Show(u.mUnitVariable.mUnknown20);Show(Bits(u.mUnitVariable.mUnknown2C[3]));
        auto r=u.mReservedArea;Show(r.x0);Show(r.y0);Show(r.x1);Show(r.y1);
        Show(bits.mBits[10]);Show(bits.mBits[11]);
    }
    void Snapshot() {
        Show(State());Show(task->mElapsed);Show(task->mReleased);Show(task->mReserved);
        UnitState();
    }
    int Step() { int delay=task->Execute();Show(delay);Snapshot();return delay; }
    bool Child() {
        auto* child=w->thread.mTaskTop;
        if (child==task) return false;
        if (auto* m=dynamic_cast<CUnitMoveTask*>(child)) {
            Show(1);Show(Bits(m->mGoal.x));Show(Bits(m->mGoal.y));Show(Bits(m->mRadiusSquared));
            delete m;
            return true;
        }
        auto* t=dynamic_cast<CUnitTeleportTask*>(child);
        Check(t && t->mTeleporter.Get()==&w->other && t->mCommand==&w->cmd);
        Show(2);Show(t->mUnknown24);Show(t->mDuration);Show(t->mCheckRange);Show(t->mSelf);
        auto p=t->mTarget.mPosition;Show(Bits(p.x));Show(Bits(p.y));Show(Bits(p.z));
        Show(t->Execute());Show(t->Execute());delete t;
        Show(task->mResult);
        return false;
    }
    void Drop() { delete task; }
    void End(const Scene& d) {
        Show(w->parent.mResult);UnitState();
        Angle(double(draw::Cosine((int(d.id)-512)*.03125f)));
        queue.mCommands.clear();w->other.mTransport=nullptr;
        Finish();
    }
};
} // namespace cmdcalltele
int main(int argc,char** argv) {
    return cmdcalltele::Run<cmdcalltele::Native>(argc,argv);
}
