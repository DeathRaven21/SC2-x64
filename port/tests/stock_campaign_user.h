#pragma once
#include "stock_world_input.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/Localization.h"
#include "../src/moho/LuaTask.h"
#include "../src/moho/UIWorldMesh.h"
#include "../src/moho/RangeOverlayLua.h"
#include "../src/moho/UIFocusLua.h"
#include "../src/moho/UIOverlayLua.h"
#include "../src/moho/UserPanel.h"
#include "../src/moho/HudControllerLua.h"
#include "../src/moho/UISessionLua.h"
#include <memory>
#include <optional>
#include <cstring>
#include <charconv>
#include <functional>

namespace stockcampaign {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

// The campaign can request a selection in OnSync before the loading
// screen closes. UnitCreated runs after the first snapshot and before
// OnSync, so a new unit's native methods are ready for GetUnitById.
struct CampaignUnits final : Listener<UserUnit*> {
    stockworld::Session& view;
    UIFocusBindings focus{view.groups,view.orders};
    UISessionBindings armies{view.groups,view.orders};
    ui::HudControllerLuaHost hudHost;
    ui::HudControllerBindings hud{view.groups,&hudHost};
    RangeOverlaySession filters;
    UIOverlayContext lookup{view.orders,filters};
    UIOverlayBindings overlays{view.groups,lookup};
    std::shared_ptr<UserPanel> panel;

    explicit CampaignUnits(stockworld::Session& session) : view(session) {}
    void Bind(bool virtualTime) {
        panel=std::make_shared<UserPanel>(view.L,view.orders);
        view.receiver.UnitCreated().Subscribe(*this);
        // SessionListeners looks up the raw OnSelectionChanged field.
        // Use the shipped handler so its PC/controller dispatch and the
        // OnUnitsSelected callback run in the original order. Limit these
        // imports to the selection scripts and reuse the active HUD modules.
        Script(view.L,R"lua(
            local modules={
                ['/lua/ui/controls/worldmesh.lua']=campaignMesh,
                ['/lua/ui/game/wlduiprovider.lua']=campaignProvider,
            }
            local function selectionImport(path)
                local key=string.lower(path)
                if modules[key] then return modules[key] end
                if key=='/lua/ui/game/gamemain_pc.lua' or key=='/lua/ui/game/gamemain_console.lua' or
                   key=='/lua/ui/game/rallypoint.lua' or key=='/lua/common/factions.lua' then
                    local env=setmetatable({import=selectionImport},{__index=_G})
                    modules[key]=env
                    doscript(key,env)
                    return env
                end
                return import(path)
            end
            local game=setmetatable({import=selectionImport},{__index=_G})
            doscript('/lua/ui/game/gamemain.lua',game)
            import('/lua/ui/game/gamemain.lua').OnSelectionChanged=game.OnSelectionChanged
        )lua");
        // UserPanel installs the wall clock. Preserve the virtual clock
        // for the CPU-only player and the scripted display checks.
        if (virtualTime) Script(view.L,"function CurrentTime() return GetGameTimeSeconds() end");
    }
    // The stock escape pod script requests selection even for a foreign
    // army. Its raw unit ID is unavailable to this player. UserSync then
    // fails at unit:GetArmy(). The session observer already reported the
    // protected callback. Retire only this error at the UI frame boundary.
    std::optional<EntId> TakeForeignSelectionError() const {
        auto* L=view.L;
        if (lua_gettop(L)!=1 || lua_type(L,1)!=LUA_TSTRING) return {};
        const auto* message=lua_tostring(L,1);
        auto* script=std::strstr(message,"UserSync.lua:");
        if (!script || !std::strstr(script,": attempt to call method 'GetArmy' (a nil value)")) return {};
        lua_getglobal(L,"Sync");
        if (lua_istable(L,-1)) lua_getfield(L,-1,"SetSelection");
        if (lua_gettop(L)!=3 || !lua_istable(L,-1) || lua_objlen(L,-1)!=1) {
            lua_settop(L,1);
            return {};
        }
        lua_rawgeti(L,-1,1);
        std::size_t length=0;
        const char* text=lua_tolstring(L,-1,&length);
        EntId id{};
        bool valid=false;
        if (text && length) {
            auto result=std::from_chars(text,text+length,id.value);
            valid=result.ec==std::errc{} && result.ptr==text+length;
        }
        lua_settop(L,1);
        const auto army=(id.value>>20)&255u;
        if (!valid || army==view.receiver.FocusArmy() ||
            !view.receiver.Player().Army(army) || view.orders.entities.count(id.value)) return {};
        lua_pop(L,1);
        return id;
    }
    void OnEvent(UserUnit* unit) override {
        Require(unit && panel->Attach(*unit),"campaign unit methods");
    }
};

struct PlayerHooks {
    std::function<void(lua_State*)> beforeInit,afterInit,afterPanels,afterBindings;
    bool virtualTime=true;
};

// The host lends command line, dialog and playback bindings. Construct
// UIWorldMeshBindings(view.groups) before calling this function. The VM
// must outlive the task stage, bindings, objective targets and controls.
template<class Host>
void ConfigurePlayer(Host& host,stockworld::Session& view,CTaskStage& tasks,
                     const PlayerHooks& hooks={}) {
    auto* L=view.L;
    view.clock=view.receiver.Clock();
    view.receiver.Player().clients=&view.client.clients;
    stockskirmish::BindCategories(L,[&] { Require(view.state.Get()==L,"creating player Lua state"); });
    // WldSessionBoot attaches the rules before the first session script.
    // The player owns a separate Lua state from the campaign menu.
    view.AttachMissionRules();
    CLuaTask::Register(L,tasks);
    RegisterPrefetchBindings(L,ResourceManager::Get());
    RegisterUserPlatform(L);
    LOC_RegisterLua(L);
    RegisterUILanguage(L);
    host.command.Register(L);
    host.feedback.Register(L);
    // The test advances one virtual display frame per beat. The real
    // userInit WaitSeconds and missiontext thread run on this clock.
    if (hooks.virtualTime) Script(L,"function CurrentTime() return GetGameTimeSeconds() end");
    if (hooks.beforeInit) hooks.beforeInit(L);
    Script(L,R"lua(
        moho=moho or {}
        doscript('/lua/userInit.lua')
        campaignMesh=import('/lua/ui/controls/worldmesh.lua')
        -- Keep the original class metatable before installing the panel imports.
        campaignProvider=import('/lua/ui/game/wlduiprovider.lua')
    )lua");
    if (hooks.afterInit) hooks.afterInit(L);
    // Use the same headless panels as the world input test, with the
    // campaign manager, transmission handler and user sync from lua.old.
    // The screen records messages and fades without presenting frames.
    Script(L,stockworld::ui);
    Script(L,R"lua(
        local campaign=setmetatable({},{__index=_G})
        doscript('/lua/ui/campaign/campaignmanager.lua',campaign)
        local display={PrintToScreen=function(data) playerSync.text=data end}
        local importUI=import
        function import(path)
            if string.lower(path)=='/lua/ui/campaign/campaignmanager.lua' then return campaign end
            if string.lower(path)=='/lua/ui/game/textdisplay.lua' then return display end
            return importUI(path)
        end
        local mission=import('/lua/ui/game/missiontext.lua')
        setmetatable(mission,{__index=_G})
        doscript('/lua/ui/game/missiontext.lua',mission)
        -- The legacy caption control receives OnGamePause. DisplayPIP
        -- owns its separate native portrait, caption timer and voice.
        mission.controls.movieBrackets={Pause=function(self,paused) self.paused=paused end}
        playerSync.dialogue=0
        function DisplayPIP(movie,bank,cue,duration)
            playerSync.dialogue=playerSync.dialogue+1
            playerSync.lastDuration=duration
        end
        function PreloadPIP(movie) playerSync.preload=movie end
        function DeactivateUI(state) playerSync.inactive=state end
        function UIGameActiveRecall() playerSync.active=true end
        function UIResearchLockHidden(state) playerSync.lock=state end
        local main=import('/lua/ui/game/gamemain.lua')
        function main.NISMode(state)
            playerSync.nis=state=='on'
            if not playerSync.nis then import('/lua/ui/game/worldview.lua').UnlockInput() end
        end
        function main.IsNISMode() return playerSync.nis or false end
        function main.FadeToBlack(duration) playerSync.fade=duration end
        function main.FadeFromBlack(duration) playerSync.fade=duration end
        function main.SwipeDownToBlack(duration) playerSync.swipe=duration end
        function main.SwipeUpFromBlack(duration) playerSync.swipe=duration end
        local w=import('/lua/ui/game/worldview.lua')
        function w.LockInput() playerSync.locked=true end
        function w.UnlockInput() playerSync.locked=false end
    )lua");
    if (hooks.afterPanels) hooks.afterPanels(L);
    // Install loading and playback after the off-screen panel definitions.
    host.groups.core.Apply(L);
    host.groups.user.Apply(L);
    if (hooks.afterBindings) hooks.afterBindings(L);
}

// The marker group owns a Lua OnFrame callback. A live view can supply its
// own frame and group bindings. The default group records layout and lets
// the caller decide when the camera is ready to project markers.
inline void ConfigureTutorial(lua_State* L,const std::function<void(lua_State*)>& widgets={}) {
    if (widgets) widgets(L);
    else Script(L,R"lua(
        local markerGroup=import('/lua/maui/group.lua')
        function markerGroup.Group()
            local function cell()
                return {Set=function(self,value) self.value=value end}
            end
            local marker={Left=cell(),Top=cell(),Height=cell(),Width=cell()}
            function marker:SetNeedsFrameUpdate(value) self.animate=value end
            function marker:DisableHitTest() self.passive=true end
            playerSync.markerGroup=marker
            return marker
        end
        function GetFrame(index) return world end
    )lua");
    Script(L,R"lua(
        local meshClass=campaignMesh
        local tutorial=setmetatable({},{__index=_G})
        local main=import('/lua/ui/game/gamemain.lua')
        function main.AddOnUIDestroyedFunction(fn) playerSync.clearMarkers=fn end
        local oldImport=import
        function import(path)
            local key=string.lower(path)
            if key=='/lua/ui/controls/worldmesh.lua' then return meshClass end
            if key=='/lua/ui/game/tutorial.lua' then return tutorial end
            return oldImport(path)
        end
        doscript('/lua/ui/game/tutorial.lua',tutorial)
    )lua");
}
} // namespace stockcampaign
