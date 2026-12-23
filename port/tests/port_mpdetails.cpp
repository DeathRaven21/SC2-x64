#include "mpdetails_fixture.h"
#include "../src/moho/MultiplayerSummary.h"
#include "../src/moho/FrontendPlayer.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/DiskBootstrap.h"
#include "../src/moho/BackgroundTask.h"
#include "../src/moho/ScriptState.h"
extern "C" {
#include <lua.h>
}

namespace mpdetails {
using namespace Moho;
static void Play(lua_State* L,Trial t) {
    FrontendPlayer platform;
    platform.platform=t.Platform();
    platform.userID=[] { return 123u+(std::uint64_t(456)<<32); };
    platform.displayName=[](std::uint64_t id) {
        Check(id==123u+(std::uint64_t(456)<<32));
        return name;
    };
    ui::Scene scene;
    ui::Element label;
    label.name=alias;
    scene.AddLayer(label);
    MultiplayerSummaryHost host;
    host.controller=t.Pad();
    host.platform=&platform;
    host.lua=L;
    host.load=[&](const char*,const char*) { return &scene; };
    host.setText=[&](ui::Element& source,const std::string& value) { Check(&source==&label);Label(value); };
    MultiplayerSummary summary(host);
    summary.Initialize();
    summary.categories.clear();
    GSMGameData game;
    for (U j=0;j<count;++j) {
        summary.categories[keys[j]]=categories[j];
        auto& row=summary.byArmy[j];
        row.counters=&summary.scores[j];
        for (U k=0;k<count;++k) if (t.Has(j,k)) (*row.counters)[keys[k]]=floats::FromBits(t.Value(j,k));
        if (!t.Present(j)) continue;
        GSMPlayerData data;
        if (t.sparse) {
            data.mUnknown10=t.Player(j);
            data.mUnknown24=t.Team(j);
            data.mUnknown28=static_cast<unsigned char>(j);
        }
        data.mUnknown14=t.Index(j);data.mUnknown1C=t.Color(j);
        data.mUnknown29=t.Faction(j);data.mUnknown2B=t.Observer(j);data.mUnknown40=t.Name(j);
        game.mPlayers.emplace(j,data);
    }
    auto manager=GameSessionManager::Create(game,0);
    host.session=manager.get();
    if (t.sparse) {
        GSMPlayerData player;
        Check(!manager->ReadSlot(1,player));
        auto& row=summary.byArmy.at(1);
        row.slot=player.mUnknown10;
        row.team=player.mUnknown24;
        Seat(false,row.slot,row.team);
    }
    summary.RefreshPlayers();
    if (t.sparse) Seat(true,summary.byArmy.at(1).slot,summary.byArmy.at(1).team);
    summary.byArmy[0].Categorize(summary.categories);
    for (auto& [j,p]:summary.byArmy) {
        Row(j,p.name,p.factionIndex,p.colorIndex,p.faction,p.flag);
        for (ArmyScore* map:{p.counters,&p.detail[0],&p.detail[1],&p.detail[2]}) {
            std::printf(" |");
            for (const auto& [k,v]:*map) Value(k,Bits(v));
        }
    }
    summary.Shutdown();
    Check(lua_gettop(L)==0);
}
} // namespace mpdetails
int main(int argc,char** argv) {
    using namespace Moho;
    mpdetails::Palette palette;
    DISK_SetFileSystem(DISK_CreateFileSystem({},"."));
    DISK_GetFileSystem()->AddSearchPath(palette.directory.c_str(),"/lua/common",true);
    int result;
    {
        ScriptState state;
        result=mpdetails::Run(argc,argv,[&](mpdetails::Trial t) { mpdetails::Play(state.Get(),t); });
    }
    DISK_SetFileSystem({});
    return result;
}
