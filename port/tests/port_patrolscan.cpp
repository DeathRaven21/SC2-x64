#include "../src/moho/AiNavigator.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/CommandPatrol.h"
#include "../src/moho/CommandTaskFactory.h"
#include "../src/moho/GameRules.h"
#include "../src/moho/Prop.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "patrolscan_fixture.h"

namespace patrolscan {
using namespace Moho;
static gpg::Vector3 V(Vec v) { return {v.x,v.y,v.z}; }
struct Rules : RRuleGameRules {
    const Data& data;
    mutable EntityCategory category;
    explicit Rules(const Data& d) : data(d) {}
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
    const EntityCategory& LookupCategory(const char* key) const override {
        category=EntityCategory{};
        U mask=data.Mask(key);
        for (U i=0;i<32;++i) if (mask&(1u<<i)) category.mSet.Add(i);
        return category;
    }
};
struct Navigator : IAiNavigator {
    void AbortMove(bool) override { std::abort(); }
    EAiNavigatorStatus GetStatus() const override { std::abort(); }
    bool GetSpeedThroughGoal() const override { std::abort(); }
    void SetSpeedThroughGoal(bool) override { std::abort(); }
    void SetMoving(bool on) noexcept override { Show(0x300+on); }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Parent : CCommandTask {
    int Execute() override { std::abort(); }
};
struct Native : CommandTaskFactory {
    Rules rules;
    Sim sim;
    RUnitBlueprint ownerBp{"scan",&rules};
    std::unique_ptr<RUnitBlueprint> bp[count];
    SpatialDB db{64,64};
    STIMap map{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{map,mask,mask,&db};
    Navigator nav;
    Army army[3];
    Unit owner{&sim},units[6];
    Prop props[3];
    Entity* refs[count]{};
    std::unique_ptr<SpatialEntry> entries[count];
    Entity* captured=nullptr;
    U kind=0;
    Parent parent;
    CUnitPatrolTask task;
    static void Init() {}
    static void Finish() {}
    U Index(Entity* e) const {
        if (!e) return ~0u;
        for (U i=0;i<count;++i) if (refs[i]==e) return i;
        std::abort();
    }
    CCommandTask* Repair(CCommandTask& p,Unit& unit) override {
        Check(&p==&parent);captured=&unit;kind=1;return nullptr;
    }
    CCommandTask* Reclaim(CCommandTask& p,const SCommandTarget& target) override {
        Check(&p==&parent && target.mType==1);
        captured=target.mEntity.Get();kind=2;return nullptr;
    }
    explicit Native(const Data& d) : rules(d) {
        sim.mCommandTasks=this;
        sim.mMap=&map;
        sim.mRules=&rules;
        sim.mOccupancy=&space;
        for (U i=0;i<3;++i) army[i].mConstant.mIndex=i;
        auto& a=army[0].mVariable;
        a.mSets[2].Add(1);a.mUnknown10C=true;
        a.mPoint164={27,32};a.mPoint174={3,-2};
        a.mUnknown16C=d.rush;a.mUnknown170=d.limit;
        owner.mArmy=&army[0];
        ownerBp.mBlueprintOrdinal=0;
        owner.mConstant.mBlueprint=&ownerBp;
        owner.GetAttributes().mValues[17]=d.radius;
        owner.GetAttributes().mCommandCaps=ERuleBPUnitCommandCaps(d.capabilities);
        owner.mNavigator=&nav;
        owner.mVariable.mTransform28.position=V(d.center);
        for (U i=0;i<count;++i) {
            auto& item=d.items[i];
            auto* e=refs[i]=i<6?static_cast<Entity*>(units+i):static_cast<Entity*>(props+i-6);
            bp[i]=std::make_unique<RUnitBlueprint>("fixture",&rules);
            bp[i]->mBlueprintOrdinal=i;
            e->mConstant.mEntity.value=0x81234560u+(i*7)%11;
            e->mConstant.mBlueprint=bp[i].get();e->mSim=&sim;e->mArmy=&army[item.army];
            if (i<6) {
                units[i].mUnitVariable.mUnknown20=item.state|(item.noEngineer?0:1LL<<54);
                units[i].mUnitVariable.mUnknown18=item.priority;
                e->mVariable.mUnknown114=item.built;e->mVariable.mUnknown115=item.dead;
                e->mVariable.mLayer=item.air?LAYER_Air:LAYER_Land;
                e->mVariable.mUnknown1C[0]=item.hp;e->mVariable.mUnknown1C[1]=item.maximum;
            }
            auto p=V(item.p);
            e->mVariable.mTransform28.position=p;
            entries[i]=std::make_unique<SpatialEntry>(db,i<6?0x100:0x200,e);
            entries[i]->Update({p,p});
            if (!item.moving) e->mVariable.mTransform44.position=p;
        }
        task.mUnit=&owner;task.mSim=&sim;task.mParent=&parent;task.mAggressive=d.aggressive;
    }
    void Insert(U index) {
        auto result=task.mReclaimed.Insert(refs[index]);
        Show(U(result.first-task.mReclaimed.mMembers.begin()));Show(result.second);
    }
    void State() {
        for (auto* e:task.mReclaimed.mMembers) Show(Index(e));
    }
    void Scan(Vec p) { Show(Index(task.SupportTarget(V(p)))); }
    void Interrupt() {
        task.mNavigating=true;
        Show(task.Interrupt());Show(task.mNavigating);Show(kind);Show(Index(captured));
        State();
        for (auto* e:refs) Check(!e->mWeakHead);
    }
};
} // namespace patrolscan

int main(int argc,char** argv) {
    return patrolscan::Cases<patrolscan::Native>(argc,argv);
}
