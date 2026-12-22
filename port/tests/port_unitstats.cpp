#include "../src/moho/ArmyStats.h"
#include "../src/moho/CommandUnits.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/ThreadDispatch.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/UnitCount.h"
#include "gpg/Log.h"
#include "unitstats_fixture.h"

namespace unitstats {
using namespace Moho;
struct Army : SimArmy {
    CArmyStats stats;
    CEconomy* GetEconomy() override { return nullptr; }
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return &stats; }
};
struct Target : gpg::LogTarget {
    void OnMessage(int category,const std::string& msg,const std::vector<std::string>&,int) override {
        if (category==1 && (msg.find("short")==0 || msg.find("long_")==0)) std::printf("[%s]",msg.c_str());
    }
};
struct Native {
    struct Spec final : ISpec {
        int NextBlueprintOrdinal() override { return 0; }
        LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
    } spec;
    Target target;
    Sim sim;
    EntityDB db;
    Army armies[2];
    std::unique_ptr<Unit[]> units=std::make_unique<Unit[]>(maximum+1);
    std::unique_ptr<RUnitBlueprint> bp[maximum+1];
    Native() {
        SIM_RegisterVariables();
        gpg::GetLogBuffer()->AddTarget(&target);
        sim.mEntities=&db;
        sim.mArmies={armies,nullptr,armies+1};
        sim.mConsole.mSender=255;
        for (U j=0;j<=maximum;++j) bp[j]=std::make_unique<RUnitBlueprint>(Name(j),&spec);
    }
    Army* Owner(U id) { return id<2 ? armies+id:nullptr; }
    void Run(Sample s) {
        CommandUnits selected;
        for (U j=0;j<8;++j) {
            auto& unit=units[j];
            unit.mArmy=Owner(s.Owner(j));
            unit.mTrackWeaponStats=(j+s.i)%2;
            Entity* e=&unit;
            auto& members=selected.mMembers;
            if (j<s.Selected()) members.InsertRange(members.end(),&e,&e+1);
        }
        for (auto& army:armies) Check(army.stats.GetItem("RealTimeStats"));
        sim.mConsole.mCheatsEnabled=s.Cheats();
        SIM_ExecuteCommand(sim,s.Command(),{nullptr,Owner(s.Sender()),&selected});
        for (U j=0;j<8;++j) Emit(units[j].mTrackWeaponStats);
        for (auto& army:armies) Emit(army.stats.GetItem("RealTimeStats",false)!=nullptr);
        for (U j=0;j<=s.Size();++j) {
            auto& unit=units[j];
            unit.mConstant.mBlueprint=bp[j==s.Size() ? maximum:s.Key(j)].get();
            unit.mConstant.mEntity=db.Allocate(s.Prefix(j));
            db.Bind(unit.GetId(),unit);
        }
        SIM_ExecuteCommand(sim,"DumpUnits");
        for (U j=0;j<=s.Size();++j) db.Release(units[j].GetId());
        for (auto& msg:sim.mConsole.mMessages) std::printf("[%s]",msg.c_str());
        sim.mConsole.mMessages.clear();
        U digest[4]{};
        sim.mSync.Final(digest);
        floats::Print(digest);
    }
    void Sort(Sample s) {
        std::vector<UnitCount> rows;
        for (U j=0;j<s.Size();++j) {
            InsertUnitCount(rows,s.Index(j),{bp[j].get(),s.Count(j)});
            Emit(U(rows.capacity()));
        }
        SortUnitCounts(rows,int(s.Budget()));
        for (const auto& row:rows) {
            U k=0;
            while (k<s.Size() && bp[k].get()!=row.blueprint) ++k;
            Check(k<s.Size());
            Emit(k);Emit(U(row.count));
        }
    }
    void Limits() {
        try { SimVectorAppendCapacity<8>(0x1fffffff);std::abort(); }
        catch (const std::length_error& e) { Check(!std::strcmp(e.what(),"vector<T> too long")); }
    }
};
} // namespace unitstats

int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return unitstats::Cases<unitstats::Native>(argc,argv);
}
