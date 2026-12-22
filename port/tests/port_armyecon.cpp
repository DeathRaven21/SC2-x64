#include "army_economy_fixture.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/UnitEconomy.h"
#include "gpg/fastvector.h"

namespace armyecon {
using namespace Moho;
static SEconValue ValueOf(const Value& v) { return {v.v[0],v.v[1],v.v[2]}; }
static void ShowValue(SEconValue v) { for (U i=0;i<3;++i) Show(Bits(v[i])); }
struct Army final : SimArmy,ICommandSpending {
    Sim* sim=nullptr;
    CEconomy economy;
    CAiBrain* brain=nullptr;
    CArmyStats* stats=nullptr;
    Sim* GetSim() const override { return sim; }
    CArmyStats* GetStats() override { Show(0xc0);return stats; }
    CAiBrain* GetBrain() const override { Show(0xb0);return brain; }
    CEconomy* GetEconomy() override { Show(0xe0+mConstant.mIndex);return &economy; }
    void Record(Unit&,const SEconValue&) override { std::abort(); }
    void RecordIncome(const SEconValue& v) override { Show(0xf0);ShowValue(v); }
};
struct Native {
    Sim sim;
    CAiBrain brain;
    CArmyStats stats;
    Army army[armies];
    std::unique_ptr<CEconRequest> req[requests];
    Native(const Case& c) {
        for (U i=0;i<armies;++i) {
            auto& a=army[i];
            sim.mArmies.push_back(&a);
            a.mConstant.mIndex=i;a.sim=&sim;
            auto& e=a.economy;
            e.mSim=&sim;e.mArmyIndex=i;
            auto& t=c.initial[i];
            e.mGiven=ValueOf(t.given);e.mRecorded=ValueOf(t.recorded);
            for (U j=0;j<3;++j) e.mTotals.mTotals[j]=t.limits[j];
            e.mTotals.mValues[0]=ValueOf(t.stored);
            e.mTotals.mValues[2]=ValueOf(t.reclaimed);
            if (c.members&(1u<<i)) army[c.owner].mVariable.mSets[ALLIANCE_Ally].Add(i);
        }
        auto& a=army[c.owner];
        a.mVariable.mValues17C[0]=c.bonus[0];a.mVariable.mValues17C[1]=c.bonus[1];
        a.stats=&stats;a.brain=&brain;
        if (c.record) brain.mCommandSpending=&a;
        a.economy.mSharing=c.sharing;
        for (U i=0;i<c.count;++i) {
            req[i]=std::make_unique<CEconRequest>(a.economy,ValueOf(c.demand[i]));
            req[i]->mAvailable=ValueOf(c.funds[i]);
        }
    }
    void Members(const Case& c) {
        auto v=army[c.owner].GetAllies();
        Show(v.size());
        for (auto a:v) Show(a ? a->mConstant.mIndex : ~0u);
    }
    void Tick(const Case& c,U tick) {
        auto& e=army[c.owner].economy;
        if (tick) { e.mGiven=ValueOf(c.nextGiven);e.mRecorded=ValueOf(c.nextRecorded); }
        e.Update();
        for (auto& value:e.mTotals.mValues) ShowValue(value);
        for (U i=0;i<c.count;++i) ShowValue(req[i]->mAvailable);
        for (auto& a:army) {
            ShowValue(a.economy.mGiven);ShowValue(a.economy.mRecorded);
            ShowValue(a.economy.mTotals.mValues[0]);
        }
        for (auto name:keys) {
            auto* item=stats.Find(name);
            Check(item!=nullptr);
            Show(item->mType.load());Show(item->mValue.load());
        }
    }
    void Extra(const Case& c) {
        army[c.owner].mVariable.mSets[ALLIANCE_Ally].Add(94);Members(c);
        std::vector<SimArmy*> v{&army[0],&army[1],&army[2]};
        v.reserve(8);
        v.insert(v.begin()+1,&army[3]);v.insert(v.begin()+3,3,&army[4]);
        for (auto* a:v) Show(a->mConstant.mIndex);
        gpg::fastvector_n<CEconomy*,2> w;
        for (auto* t:{&army[2].economy,&army[4].economy}) w.InsertRange(w.begin(),&t,&t+1);
        for (auto* t:w) Show(t->mArmyIndex);
        auto* original=w.begin();
        w.ResetStorage();
        Check(w.empty() && w.capacity()==2 && w.begin()==original);
        for (auto* t:{&army[1].economy,&army[2].economy,&army[3].economy}) w.InsertRange(w.begin(),&t,&t+1);
        Check(w.begin()!=original && w.size()==3);
        for (auto* t:w) Show(t->mArmyIndex);
        w.ResetStorage();
        Check(w.empty() && w.capacity()==2 && w.begin()==original);
    }
};
} // namespace armyecon
int main(int argc,char** argv) { return armyecon::Cases<armyecon::Native>(argc,argv); }
