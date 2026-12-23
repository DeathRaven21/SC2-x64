#include "MultiplayerSummary.h"
#include "DoScript.h"
#include "FrontendPlayer.h"
#include "GameSessionManager.h"
#include "LuaTable.h"
#include "PostGameReport.h"
#include "gpg/Str.h"
#include "../gpg/FloatMath.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
LuaObject Item(const LuaObject& table,unsigned index) {
    if (!LuaIsTable(table)) return {};
    lua_State* L=table.State();
    table.Push();
    lua_rawgeti(L,-1,int(index+1));
    LuaObject item(L,-1);
    lua_pop(L,2);
    return item;
}
LuaObject FactionColors(lua_State* L) {
    if (!L) return {};
    lua_newtable(L);
    LuaReference env(L,-1);
    LuaObject table(L,-1);
    lua_pop(L,1);
    if (!DoScript(L,"/lua/common/GameColors.lua",&env)) return {};
    return LuaRawField(LuaRawField(table,"GameColors"),"FactionColors");
}
std::string Flag(const LuaObject& colors,unsigned faction,int color) {
    auto entry=Item(Item(colors,faction),unsigned(color));
    auto flag=LuaRawField(entry,"ui_flag");                                   // 0xecbce0
    if (!flag.Push()) return {};
    auto* L=flag.State();
    const char* p=lua_tostring(L,-1);
    std::string result=p?p:"";
    lua_pop(L,1);
    return result;
}
} // namespace

void SummaryPlayer::Categorize(std::map<std::string,int> categories) {
    if (!counters) return;
    for (const auto& [key,category]:categories) {
        if (category<1 || category>3) continue;
        // The two subscripts use the C string and insert absent counters.
        detail[category-1][key.c_str()]=gpg::LoadX87((*counters)[key.c_str()]);
    }
}

bool MultiplayerSummary::ReadGame(GSMGameData& game) const {
    if (host.readGame) {
        host.readGame(game);
        return true;
    }
    return host.session && host.session->ReadGame(game);
}

void MultiplayerSummary::RefreshPlayers() {
    if (!host.controller && scene && host.platform && host.platform->platform) {
        if (host.platform->userID && host.platform->displayName)
            SetText(scene->Find("label_gamertag"),host.platform->PlatformName().Text());
    }
    auto colors=FactionColors(host.lua);
    GSMGameData game;
    if (!ReadGame(game)) return;
    for (const auto& pair:game.mPlayers) {
        const auto& p=pair.second;
        if (p.mUnknown2B) continue;
        auto& row=byArmy[p.mUnknown14];
        row.colorIndex=p.mUnknown1C;
        row.flag=Flag(colors,p.mUnknown29,row.colorIndex);
        row.name=p.mUnknown40;
        row.factionIndex=p.mUnknown29;
        ui::PostGameReport::Player icon;
        icon.faction=p.mUnknown29;
        row.faction=gpg::STR_Printf("/textures/ui/common/360/hd/skirmish/faction_%s.dds",icon.FactionName());
        // 0xca822b..0xca822e updates the assigned army's team. The ID
        // from the earlier seat lookup survives even when that lookup missed.
        row.team=p.mUnknown24;
        if (!host.controller) {
            gpg::STR_Replace(&row.flag,"360/hd","pc/frontend");
            gpg::STR_Replace(&row.faction,"360/hd","pc/frontend");
        }
        row.Categorize(categories);
    }
}
} // namespace Moho
