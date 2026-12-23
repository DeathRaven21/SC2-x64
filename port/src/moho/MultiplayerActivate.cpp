#include "MultiplayerSummary.h"
#include "GSMGameData.h"
#include "Localization.h"
#include "LuaPath.h"
#include "LuaTable.h"
#include "ScenarioInfo.h"
#include "UIMap.h"
#include "gpg/Str.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
std::string ScenarioLabel(const MultiplayerSummaryHost& host,const std::string& path) {
    auto* script=host.scenarioLua?host.scenarioLua:host.lua;
    if (!script) return {};
    auto info=ReadScenarioInfo(script,path);
    if (!LuaIsTable(info)) return {};
    auto key=host.controller && !LuaIsNil(LuaGetByName(info,"x360_name"))?"x360_name":"name";
    auto name=LuaGetByName(info,key);
    if (!name.Push()) return {};
    auto* text=lua_tostring(script,-1);
    std::string title=text?text:"";
    lua_pop(script,1);
    return LOC(host.lua,title.c_str());
}

std::string TimeLabel(const UIClock& clock,const std::string& caption) {
    double ticks=double(clock.tick?*clock.tick:0)+(clock.fraction?*clock.fraction:0.f);
    double seconds=ticks*.1f;
    float hours=float(int(seconds*(1./3600.)));
    float elapsed=hours*3600.f;
    int minutes=int((seconds-elapsed)*(1./60.));
    // The final seconds are rounded by the formatter, even when that
    // displays 60. The hour and minute components were truncated earlier.
    seconds-=elapsed+minutes*60.;
    return gpg::STR_Printf("%s > %02.0f:%02.0f:%02.0f",caption.c_str(),double(hours),double(minutes),seconds);
}
} // namespace

void MultiplayerSummary::MapAndTime(const GSMGameData& game) {
    SetText(Find("label_title"),Localized("multiplayer_summary"));
    profiles.clear();
    if (host.controller) {
        unsigned index=0;
        for (const auto& entry:game.mPlayers) {
            const auto& player=entry.second;
            if (player.mUnknown2B) continue;
            ui::MapSlot<8>(profiles,index++)=player.mUnknown2A;
            if (prompt) prompt->SetVisible(player.mUnknown2A && host.pauseBlocked);
        }
    }
    SetText(Find("label_mapname"),ScenarioLabel(host,game.mUnknown64));
    if (auto* label=Find("label_matchtime")) SetText(label,TimeLabel(host.clock,Localized("match_time")));
    const char* map=game.mUnknown48.c_str();
    Image(Find(host.controller?"op_image":"map_image"),
          gpg::STR_Printf(host.controller?"/maps/%s/%s_ui_mapimage.dds":"/maps/%s/%s_PC_mapshot.dds",map,map));
    if (host.controller) {
        for (auto* item:selected) if (item) item->SetVisible(false);
        if (current<selected.size() && selected[current]) selected[current]->SetVisible(true);
        bool present=ui::MapSlot<8>(profiles,current);
        if (prompt) prompt->SetVisible(present && host.pauseBlocked);
    }
}

void MultiplayerSummary::Activate(bool state) {
    SetVisible(scene && state);
    if (!scene) return;
    if (state) {
        if (host.hideHud) host.hideHud();
        if (host.command) host.command("ren_Oblivion true");
        RefreshPlayers();
        host.transitions.SetVisible(*scene,true);
        if (host.controller) {
            if (host.dismissDialog) host.dismissDialog();
            previousFocus=host.focused?host.focused():nullptr;
            if (host.focus) host.focus(Find("g_allsummary"));
            if (host.stopVibration) host.stopVibration();
        }
        ShowOverview();
        GSMGameData game;
        ReadGame(game);
        MapAndTime(game);
    } else {
        if (host.command) host.command("ren_Oblivion false");
        host.transitions.SetVisible(*scene,false);
        stat=0;
        if (host.controller && previousFocus && host.focus) host.focus(previousFocus);
    }
    if (host.controller) {
        if (host.navigation) *host.navigation=state;
        if (host.cursor) host.cursor(!state);
    }
}
} // namespace Moho
