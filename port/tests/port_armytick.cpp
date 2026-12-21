#include "ai_brain_lua.h"
#include "army_tick_fixture.h"
#include "../src/moho/ArmyDebug.h"
#include "../src/moho/ArmyTriggers.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/SimBeat.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/Unit.h"

namespace armytick {
using namespace aibrain64;
struct Rules : Catalog {
    mutable U hits=0;
    EntityCategory empty;
    const EntityCategory& LookupCategory(const char* key) const override {
        Check(!std::strcmp(key,"MASSEXTRACTION"));++hits;
        return empty;
    }
};
struct Probe final : CTask {
    Probe() : CTask(nullptr) {}
    U index=0;
    SimArmy* owner=nullptr;
    int Execute() override {
        Number(index);
        if (index==3) owner->SetUnitCap(owner->UnitCap()+.25f);
        return 1;
    }
};
struct Native : Host,SimBeatServices {
    // Exercise the shipped TickArmy implementation directly. The other
    // beat phases are independently covered by simbeat.
    void BindRules(Sim&) override { std::abort(); }
    void UpdatePaths(int) override { std::abort(); }
    void UpdateRecon(IAiReconDB&,unsigned) override { std::abort(); }
    void AfterRecon() override { std::abort(); }
    void CleanupUnit(Unit&) override { std::abort(); }
    void DestroyEntity(Entity&) override { std::abort(); }
    void AfterEntities() override { std::abort(); }
    void UpdateDecals(Sim&) override { std::abort(); }
    void UpdateChecksum(Sim&) override { std::abort(); }
    Rules catalog;
    EntityDB db;
    CTaskStage stage[6];
    Probe tasks[6];
    RUnitBlueprint bp[3]{{"a",&catalog},{"b",&catalog},{"c",&catalog}};
    Unit units[3];
    HeightMap height{64,32};
    STIMap map{height};
    ScenarioGraphs graphs;
    Vm game{*this};
    Army& army=game.army;
    CEconomy economy{&sim,0,{}};
    CEconRequest request{economy,{25.f,80.f,4.f}};
    CInfluenceMap imap;
    CArmyStatItem* pulse=nullptr;
    Native() {
        game.Initialize(setup);
        sim.mRules=&catalog;sim.mMap=&map;sim.mEntities=&db;sim.mGraphs=&graphs;
        sim.mLua=game.L;sim.mArmies={&army};
        army.mConstant.mIndex=0;army.economy=&economy;
        for (U j=0;j<3;++j) {
            auto& u=units[j];
            u.mSim=&sim;u.mConstant.mEntity.value=10+j;u.mConstant.mBlueprint=bp+j;
            Check(db.Index(u));
            economy.mTotals.mTotals[j]=63;
        }
        economy.mSharing=false;
        for (U j=0;j<6;++j) {
            tasks[j].owner=&army;tasks[j].index=j;
            game.self.mTaskStages[j]=stage+j;
            stage[j].NewThread(tasks+j,false);
        }
        imap=CInfluenceMap(sim,army);
        army.mInfluenceMap=&imap;
        pulse=army.stats.CachedFloat("test");
        SetStatMode(*pulse,STAT_PULSE_TICK);
        army.stats.EnsureTrigger("earned");
        army.stats.AddTriggerCondition("earned","test",TRIGGER_GreaterThanOrEqual,0,catalog.empty);
        SIM_RegisterVariables();
    }
    template<class T> void Set(const char* name,T value) {
        auto* var=dynamic_cast<TSimConVar<T>*>(CSimConCommand::Find(name));
        Check(var!=nullptr);
        var->Get(sim)=value;
    }
    void Step(U n) {
        sim.mTick=int(Tick(n));sim.mFocusArmy=Focus(n);sim.mPreviousFocusArmy=PriorFocus(n);
        Set("AI_DebugArmyIndex",Enemy(n));
        Set("AI_RenderDebugAttackVectors",Vectors(n));
        Set("AI_RenderDebugPlayableRect",Visible(n));
        Set("AI_DebugPathGraphs",Graphs(n));
        auto& data=army.mVariable;
        data.mUnknown16C=int(n%8)-2;
        army.SetUnitCap(Cap(n));pulse->mValue.store(int(Bits(float(n)+.5f)));
        for (U j=0;j<3;++j) {
            bp[j].mGeneral.mCapCost=Cost(n,j);
            units[j].mUnitVariable.mUnknown20=n&(1u<<j) ? std::uint64_t(1)<<40:0;
            units[j].mArmy=(n+j)%4 ? &army:nullptr;
        }
        army.SetAlliance(Target(n),EAlliance(Alliance(n)));
        for (auto& set:data.mSets) Number(set.Contains(Target(n)));
        for (auto* p=sim.mDirty.mNext;p!=&sim.mDirty;p=p->mNext)
            Number(static_cast<Entity::DirtyLink*>(p)->entity->mConstant.mEntity.value);
        economy.mGiven={1.5f,Income(n),.4f};
        TickArmy(army);
        Number(game.self.mCurrentEnemy==&army);
        Number(data.mUnknown16C);Number(data.mUnknownB8);
        Number(Bits(data.mValues17C[2]));Number(Bits(data.mValues17C[3]));Number(catalog.hits);
        Number(pulse->mValue.load());Number(pulse->mPrevValue.load());Number(army.stats.Triggers().size());
        for (auto key:labels) Number(army.stats.Find(key)->mValue.load());
        for (U j=0;j<3;++j) Number(Bits(request.mAvailable[j]));
        Number(sim.mPendingRequest ? sim.mPendingRequest->lines.size()+1:0);
        sim.mPendingRequest.reset();
        std::printf("%s",Result(game.vm).c_str());
    }
    ~Native() {
        for (auto& unit:units) db.Unindex(unit);
        for (auto*& ptr:game.self.mTaskStages) ptr=nullptr;
    }
};
} // namespace armytick
int main(int argc,char** argv) { return armytick::Run<armytick::Native>(argc,argv); }
