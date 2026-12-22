#include "freshscript.h"
#include "armyscore_fixture.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/ArmyScore.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/UserFrame.h"

namespace armyscore {
using namespace Moho;
struct Bindings {
    explicit Bindings(LuaInitGroups&) {}
};
struct Manager final : CClientManagerImpl {
    Manager():CClientManagerImpl(0,0,false) {}
    void Broadcast(const CMessage&) override { std::abort(); }
};

static void Play(Sim& sim,const Trial& t) {
    for (U j=0;j<t.count;++j) {
        auto* stats=sim.mArmies[j]->GetStats();
        stats->Set("Enemies_Killed",t.Kills(j));
        stats->Set("Economy_TotalProduced_Energy",t.Energy(j));
        stats->Set("Units_History",t.Built(j,0)+t.Built(j,1));
        for (U i=0;i<2;++i) {
            auto* bp=dynamic_cast<RUnitBlueprint*>(sim.mRules->AtOrdinal(i));
            Verify(bp);
            stats->AddBlueprintStat("Units_History",bp,t.Built(j,i));
        }
    }
    Manager manager;
    CMarshaller send{manager};
    CSimDriver driver{send};
    UserCommandDB db{0};
    SimConsoleContext view;
    UserOrderContext orders{driver,db,view};
    orders.rules=sim.mRules;
    UserFrameReceiver user(orders,256,256);
    SimFramePublisher publisher(sim);
    for (U stage=0;stage<3;++stage) {
        sim.mTick=int(t.Tick(stage));
        sim.mArmyStatsSyncRequested=stage!=1;
        auto frame=publisher.Publish();
        Verify(!sim.mArmyStatsSyncRequested && frame.mArmyStatsSyncRequested==(stage!=1));
        Verify(frame.mArmyScores.size()==(stage==1?0:t.count));
        user.Apply(frame);
        if (stage!=1) Verify(user.ArmyScores()==frame.mArmyScores);
        frame.mArmyScores.clear();
        auto copy=user.CopyArmyScores();
        Verify(copy.size()==t.count);
        for (auto& [army,values]:copy) {
            Show(U(army));Show(U(values.size()));
            for (const auto& [name,value]:values) Cell(name.c_str(),Bits(value));
        }
        const auto& source=copy.begin()->second;
        for (U i=0;i<20;++i) {
            ArmyScoreTable::value_type value{t.Extra(i),source};
            auto it=(i&1)?copy.insert(value).first:copy.insert(copy.begin(),value);
            Verify(it->first==value.first);
            Show(U(it->first));Show(U(copy.size()));
        }
        for (auto& entry:copy) Show(U(entry.first));
        for (auto i=copy.rbegin();i!=copy.rend();++i) Show(U(i->first));
        auto last=std::prev(copy.end());
        Verify(copy.erase(std::next(copy.begin()),last)==last && copy.size()==2);
        Show(U(copy.begin()->first));Show(U(last->first));
    }
    if (t.n%17==6) {
        int top=lua_gettop(sim.mLua);
        freshscript::Probe(sim.mLua,
            "local brain=import('/lua/sim/aibrain.lua').AIBrain\n"
            "function brain:CalculateScore() error('score test') end");
        Verify(CalculateArmyScore(*sim.mArmies.front()->GetBrain())==0);
        Verify(lua_gettop(sim.mLua)==top);
    }
}
} // namespace armyscore

int main(int argc,char** argv) {
    return freshscript::Cases<armyscore::Trial,armyscore::Bindings>(argc,argv,armyscore::Play);
}
