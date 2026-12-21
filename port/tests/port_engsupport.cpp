#include "platoon_order_host.h"
#include "engsupport_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/PlatoonEngineerSupport.h"
#include "../src/moho/SkirmishBlueprint.h"

namespace support {
using namespace aibrain64;
struct Data : porder::Rules {
    Scenario q;
    EntityCategory engineers;
    explicit Data(Scenario test) : q(test) {
        for (int i=0;i<N;++i) if (q.Engineer(i)) engineers.mSet.Add(32+i);
    }
    EntityCategory ParseCategory(const char* key) override {
        Check(!std::strcmp(q.Selection(),key));
        Value(0x70);
        EntityCategory result;
        for (int j=0;j<N;++j) if (q.Candidate(j)) result.mSet.Add(32+j);
        return result;
    }
    const EntityCategory& LookupCategory(const char* key) const override {
        if (!std::strcmp(key,"ENGINEER")) { Value(0x71);return engineers; }
        return Rules::LookupCategory(key);
    }
};
static gpg::Vector3 Vec(Point p) { return {p.x,p.y,p.z}; }
struct Native : porder::Native {
    Scenario q;
    Data data;
    SpatialDB spatial{16,16};
    gpg::BitArray2D mask{16,16};
    BuildOccupancy space{terrain,mask,mask,&spatial};
    std::unique_ptr<SpatialEntry> entries[N];
    AiSkirmishBase base;
    AiSkirmishItem item;
    RAiSkirmishEngineerBlueprint spec{"job",&data};
    RAiSkirmishFactoryBlueprint other{"other",&data};
    PlatoonTask* task=nullptr;
    ScopedWeakPtr<Unit>* builder=nullptr;
    explicit Native(Scenario t) : porder::Native(Trial{t.Empty()?13:11}),q(t),data(t) {
        game.enemy.mConstant.mIndex=4;
        sim.mRules=&data;sim.mOccupancy=&space;
        base.mPosition=Vec(q.Base());base.mState->mRadius=q.Radius();
        spec.mCategoryCheck=q.Selection();spec.mCategoryCheckRadius=0;
        item.mBlueprint=q.HasSpec()?static_cast<const RAiSkirmishItemBlueprint*>(&spec):&other;
        item.mCount=12;platoon.mItem=&item;
        for (int j=0;j<N;++j) {
            auto& u=units[j];
            if (q.Foreign(j)) u.mArmy=&game.enemy;
            u.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(q.Allowed()?-1:0);
            u.GetAttributes().mUnknownB6=q.Repairable(j);
            if (q.HasOwner()) u.mSkirmishBase=&base;
            u.mSkirmishItem=&item;
            for (int k=0;k<N;++k) if (q.Guard(j,k)) u.mGuards.Insert(units+k);
            auto b=q.Bounds(j);
            entries[j]=std::make_unique<SpatialEntry>(spatial,0x100,&u);
            entries[j]->Update({Vec(b.low),Vec(b.high)});
            u.mVariable.mTransform28.position=Vec(q.Location(j));
            if (j==1 && q.Extra()) platoon.Assign(u,SQUADCLASS_Attack);
            u.mVariable.mUnknown114=q.Unfinished(j) && j;
            u.mVariable.mUnknown115=q.Dead(j);
            u.mUnknown1A1=q.Removed(j);
            u.mUnitVariable.mUnknown20=q.State54(j)?1ll<<54:0;
        }
    }
    void Begin() {
        platoon.mController=std::make_unique<RootPlatoonTask>(platoon);
        auto& root=*platoon.mController;
        if (q.Assist()) {
            PlatoonEngineerAssistTask temp(root);
            Value(temp.mBuilder.Get()!=nullptr);
        } else {
            PlatoonEngineerRepairUnfinishedTask temp;
            Check(!temp.mBuilder.Get() && !temp.mThread);
        }
        root.mType=q.Assist()?ESKIRMISHPLATOONTASK_EngineerAssist:ESKIRMISHPLATOONTASK_EngineerRepairUnfinished;
        Check(!root.Execute());
        task=dynamic_cast<PlatoonTask*>(root.mThread->mTaskTop);
        if (q.Assist()) builder=&dynamic_cast<PlatoonEngineerAssistTask&>(*task).mBuilder;
        else builder=&dynamic_cast<PlatoonEngineerRepairUnfinishedTask&>(*task).mBuilder;
    }
    int Step(bool next) {
        if (next && q.Kill()) builder->Get()->mVariable.mUnknown115=true;
        if (next && q.Expire()) WEAK_InvalidateAll(builder->Get()->IUnit::mWeakHead);
        Value(builder->Get()?builder->Get()->GetId().value:0);
        int result=task->Execute();
        Value(result);Value(task->mPhase);
        Value(item.mCount);
        for (auto& u:units) Value(u.mSkirmishItem==&item);
        return result;
    }
    void Close() {
        platoon.mController.reset();
        for (auto& u:units) Check(!u.IUnit::mWeakHead);
    }
};
} // namespace support

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return support::Cases<support::Native>(argc,argv);
}
