#pragma once
#include "stock_world_input.h"
#include "../src/moho/LanguageSettings.h"
#include "../src/moho/Localization.h"
#include "../src/moho/LuaTask.h"
#include "../src/moho/UIWorldMesh.h"
#include <functional>

namespace stockcampaign {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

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
        mission.controls.movieBrackets={}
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
