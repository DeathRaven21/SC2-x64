#include "PostGameReport.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "Sim.h"
#include "SimArmy.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {

int ToPoints(float value) {
    return value>=-2147483648.f && value<2147483648.f ?
        int(value):std::numeric_limits<int>::min();
}

// 0x829bb0 calls the army brain's CalculateScore with the brain as self and
// truncates the number returned by the game script. A snapshot-only host
// can also provide the published value without a bound brain.
int Points(lua_State* L,SimArmy& army) {
    if (auto* brain=army.GetBrain(); brain && brain->Table().State()) {
        std::vector<LuaObject> results;
        if (brain->Call("CalculateScore",results) && !results.empty() && results[0].Push()) {
            auto* state=results[0].State();
            float value=lua_tonumber(state,-1);
            lua_pop(state,1);
            return ToPoints(value);
        }
        return 0;
    }
    if (!L) return 0;
    const int top=lua_gettop(L);
    lua_getglobal(L,"Sync");
    if (lua_istable(L,-1)) lua_getfield(L,-1,"Score");
    if (lua_istable(L,-1)) lua_rawgeti(L,-1,int(army.mConstant.mIndex+1));
    if (lua_istable(L,-1)) lua_getfield(L,-1,"score");
    int result=ToPoints(lua_tonumber(L,-1));
    lua_settop(L,top);
    return result;
}

std::string Amount(float value) {
    char buffer[64];
    std::snprintf(buffer,sizeof buffer,"%.0f",double(value));
    return buffer;
}

} // namespace

const char* PostGameReport::Player::FactionName() const {
    return faction==1?"cybran":faction==2?"illuminate":"uef";
}

PostGameReport CaptureSkirmishReport(const Sim& sim,const SkirmishSetup::Map& map,
                                     const std::vector<int>& teams,unsigned playerArmy) {
    PostGameReport report;
    report.mapName=map.name;
    report.mapshot=map.mapshot;
    report.ticks=sim.mTick;
    report.localArmy=playerArmy;
    // 0xca6c60 records the last still-active army. The second pass tests
    // the enemy bit set at +0x118 against that index, so a defeated ally
    // can still be on the winning team.
    unsigned survivor=0;
    for (auto* army:sim.mArmies)
        if (army && !army->mVariable.mUnknown160) survivor=army->mConstant.mIndex;
    for (unsigned i=0;i<sim.mArmies.size();++i) {
        auto* army=sim.mArmies[i];
        if (!army) continue;
        auto& player=report.players.emplace_back();
        player.army=army->mConstant.mIndex;
        player.won=!army->IsEnemy(survivor);
        if (player.army==playerArmy) report.victory=player.won;
        player.name=army->mConstant.mPlayerName;
        player.faction=army->mVariable.mFaction;
        player.color=army->mVariable.mPlayerColor;
        if (i<teams.size()) player.team=teams[i];
        // The PC tabs consume these fourteen entries from 0x823830.
        auto* stats=army->GetStats();
        for (unsigned j=0;j<player.values.size();++j) {
            auto* item=stats?stats->Find(PostGameReport::Keys[j]):nullptr;
            player.values[j]=Amount(item?StatFloat(*item):0.f);
        }
        player.score=std::max(0,Points(sim.mLua,*army));
    }

    // 0xcaa130 uses the first winning player's score to normalize both
    // columns. The PC rows keep their army order even for larger scores.
    auto first=std::find_if(report.players.begin(),report.players.end(),
                            [](const auto& row){ return row.won; });
    if (first!=report.players.end() && first->score>0)
        for (auto& row:report.players)
            row.fill=std::min(1.f,float(row.score)/float(first->score));

    // 0xca9c20 compares the already formatted label strings. 0xca8da0
    // highlights every maximum, including ties after rounding.
    for (unsigned j=0;j<std::size(PostGameReport::Keys);++j) {
        int highest=std::numeric_limits<int>::min();
        for (auto& row:report.players)
            highest=std::max(highest,std::atoi(row.values[j].c_str()));
        for (auto& row:report.players)
            if (std::atoi(row.values[j].c_str())==highest) row.leaders|=1u<<j;
    }
    return report;
}
} // namespace Moho::ui
