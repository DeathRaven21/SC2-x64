#include "../src/moho/PostGameReport.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimArmy.h"
#include "postgame_fixture.h"
extern "C" {
#include <lua.h>
}

namespace postgame {
using namespace Moho;
struct Army final : SimArmy {
    CArmyStats stats;
    CAiBrain brain;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return const_cast<CAiBrain*>(&brain); }
    CArmyStats* GetStats() override { return &stats; }
};

struct Player {
    ScriptState vm;
    Sim sim;
    SkirmishSetup::Map map;
    Player() {
        sim.mLua=vm.Get();
        map.name="map";
        map.mapshot="image";
        Army army;
        sim.mArmies.push_back(&army);
        if (vm.Run("Sync={Score={{score=33.5}}}","@score")) std::abort();
        auto saved=ui::CaptureSkirmishReport(sim,map);
        if (saved.players[0].score!=33 || lua_gettop(sim.mLua)) std::abort();
        sim.mArmies.clear();
    }
    Result Show(const Input& in) {
        Result out;
        if (vm.Run(in.Script(),"@score")) std::abort();
        ui::PostGameReport report;
        {
            std::vector<int> teams;
            Army armies[8];
            sim.mTick=int(in.n)*317;
            for (U i=0;i<in.players;++i) {
                auto& army=armies[i];
                sim.mArmies.push_back(&army);
                teams.push_back(in.Team(i));
                army.mConstant.mIndex=i;
                army.mConstant.mPlayerName=in.Name(i);
                army.mVariable.mUnknown160=in.Defeated(i);
                army.mVariable.mFaction=int(in.Faction(i));
                army.mVariable.mPlayerColor=0xff000000u+i;
                for (U j=0;j<in.players;++j)
                    army.mVariable.mSets[in.Enemy(i,j)?ALLIANCE_Enemy:ALLIANCE_Ally].Add(j);
                for (U k=0;k<14;++k) army.stats.Set(counters[k],in.Value(i,k));
                lua_getglobal(sim.mLua,("army"+std::to_string(i)).c_str());
                if (!army.brain.Attach(LuaObject(sim.mLua,-1))) std::abort();
                // The first reference metatable lookup also leaves a registry miss.
                lua_settop(sim.mLua,0);
            }
            report=ui::CaptureSkirmishReport(sim,map,teams,in.local);
            sim.mArmies.clear();
        }
        if (report.mapName!=map.name || report.mapshot!=map.mapshot || report.ticks!=sim.mTick ||
            report.localArmy!=in.local || report.players.size()!=in.players || lua_gettop(sim.mLua))
            std::abort();
        out.won=report.victory;
        U nw=0,nl=0;
        for (U j=0;j<14;++j) out.keys[j]=report.Keys[j];
        for (U i=0;i<in.players;++i) {
            const auto& src=report.players[i];
            if (src.army!=i || src.faction!=int(in.Faction(i)) || src.color!=0xff000000u+i) std::abort();
            auto& row=out.players[i];
            auto& side=src.won?out.winners[nw++]:out.losers[nl++];
            row.name=side.name=src.name;
            row.faction=src.FactionName();
            row.team=side.team=src.team==-1?" ":std::to_string(src.team);
            side.fraction=Raw(src.fill);
            side.score=std::to_string(src.score);
            for (U j=0;j<14;++j) row.values[j]=src.values[j];
            row.best=src.leaders;
        }
        return out;
    }
};
} // namespace postgame

int main(int argc,char** argv) { return postgame::Run<postgame::Player>(argc,argv); }
