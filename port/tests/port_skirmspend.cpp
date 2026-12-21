#include "skirmspend_fixture.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishItem.h"
#include "../src/moho/AiSkirmishSpending.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "../src/moho/Unit.h"
#include "gpg/Log.h"
#include <windows.h>

namespace skirmspend {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Army : SimArmy {
    Sim sim;
    CEconomy econ;
    CAiBrain brain;
    CArmyStats stats;
    Sim* GetSim() const override { return const_cast<Sim*>(&sim); }
    CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
    CArmyStats* GetStats() override { return &stats; }
    CEconomy* GetEconomy() override { Value(0xec);return &econ; }
};
struct Base : AiSkirmishBase {
    void UnitIdle(Unit&) override { std::abort(); }
};
struct Logger : gpg::LogTarget {
    void OnMessage(int,const std::string& text,const std::vector<std::string>&,int) override {
        std::puts(text.c_str());
    }
};

struct Native {
    EntityDB db;
    Army army;
    Spec spec;
    RAiSkirmishArchetypeBlueprint plan{"test",&spec};
    RAiSkirmishItemBlueprint bp{"cost",&spec};
    AiSkirmishItem item;
    Unit unit;
    Base bases[2];
    std::unique_ptr<AiSkirmishResourceManager> local[2];
    std::unique_ptr<AiSkirmishSpending> manager;
    explicit Native(Data d) {
        auto& sim=army.sim;
        sim.mArmies.push_back(&army);sim.mEntities=&db;
        manager=std::make_unique<AiSkirmishSpending>(army.brain,sim);
        army.brain.mArmy=&army;
        army.brain.mSim=&sim;
        army.brain.mCommandSpending=manager.get();
        auto& e=army.econ;
        e.mSim=&sim;e.mArmyIndex=0;
        e.mTotals.mTotals[0]=256;e.mTotals.mTotals[1]=204;e.mTotals.mTotals[2]=20;
        e.mTotals.mValues[0]={d.Energy(),d.Mass(),0};
        for (U j=0;j<2;++j) {
            local[j]=std::make_unique<AiSkirmishResourceManager>(sim);
            auto& base=bases[j];
            base.mResources=local[j].get();
            base.mIncomeWeight=d.Weight(j);
            base.mPosition={float(j),0,3};
            if (d.Count()) manager->mBases.emplace(Names[j],&base);
        }
        for (U key=0;key<3;++key) {
            auto type=ESkirmishResourceType(key);
            plan.mEconomyPlan.push_back({type,6.f+key,.125f,8.f+key,.15625f});
            for (auto& b:local) {
                b->AddType(type,ECON_MASS,.125f,6.f+key);
                b->AddType(type,ECON_ENERGY,.15625f,8.f+key);
            }
        }
        plan.mEconomyPlan.push_back({});
        manager->ApplyPlan(plan);
        item.mBlueprint=&bp;
    }
    ~Native() { army.brain.mCommandSpending=nullptr; }
    void Initial() {
        manager->GiveRemainder();
        manager->GiveRemainder(bases);
    }
    void Query() {
        for (auto* s:{"alpha","Alpha","nothing","reserve-lane-long"}) {
            auto* p=manager->FindBase(s);
            Value(!p ? 0:p==bases ? 1:2);
        }
        for (auto x:{0.f,-0.f,1.f,2.f}) Value(manager->HasBaseAt({x,0,3}));
    }
    void Weight(const char* name,float delta) { manager->AdjustWeight(name,delta); }
    void Parameters() {
        manager->SetPercent(ESKIRMISHRES_Defense,ECON_MASS,.25f);
        manager->SetCap(ESKIRMISHRES_Defense,ECON_MASS,1.625f);
        manager->AdjustPercent(ESKIRMISHRES_Defense,ECON_MASS,-.0625f);
        manager->SetPercentFromCap(ESKIRMISHRES_Defense,ECON_MASS,-1.5f);
    }
    void Income(float value) { manager->RecordIncome({value,value*.63f,13.f}); }
    void Beat(float value) {
        army.econ.mGiven={value,value*.317f,3.f};
        army.econ.Update();
    }
    void Charge(float amount,U type,U mode) {
        unit.mSkirmishBase=mode ? bases+mode-1:nullptr;
        unit.mSkirmishItem=mode==1 ? &item:nullptr;
        bp.mSkirmishResourceType=ESkirmishResourceType(type);
        manager->Record(unit,{amount,amount*.71f,27});
    }
    void Show() {
        auto& v=army.econ.mTotals.mValues[0];
        Value(Bits(v.mEnergy));Value(Bits(v.mMass));
        for (auto& b:bases) Value(Bits(b.mIncomeWeight));
        for (auto* b:{manager->mResources.get(),local[0].get(),local[1].get()}) {
            for (auto r:{ECON_MASS,ECON_ENERGY}) {
                for (U key:{0u,1u,2u,Slush}) Value(Bits(b->Stored(ESkirmishResourceType(key),r)));
            }
        }
        for (float e:{.01f,250.f}) Value(manager->MatchesEconomy(e));
    }
    void Print() { manager->PrintResourceData(); }
};
} // namespace skirmspend

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    skirmspend::Logger logger;
    gpg::GetLogBuffer()->AddTarget(&logger);
    Moho::SKIRMISH_RegisterEnums();
    try { return skirmspend::Cases<skirmspend::Native>(argc,argv); }
    catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 3; }
}
