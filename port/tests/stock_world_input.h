#pragma once
#include "../src/moho/DiskBootstrap.h"
#include "stock_skirmish_native.h"
#include "stock_ui_preferences.h"
#include "stock_pause_sound.h"
#include "../src/moho/Camera.h"
#include "../src/moho/MauiKeyCode.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/CategoryLua.h"
#include "../src/moho/UserLuaConsole.h"
#include "../src/moho/UIKeyMap.h"
#include "../src/moho/UIClock.h"
#include "../src/moho/DiskWatchListener.h"
#include "../src/moho/WldUIProvider.h"
#include "../src/moho/WldSessionLua.h"
#include "../src/moho/GameSessionManager.h"
#include "../src/moho/SessionLaunch.h"
#include "../src/moho/LuaTransfer.h"
#include "../src/moho/UserFrameServices.h"
#include "../src/moho/UIConsole.h"
#include "../src/moho/UIState.h"
#include <utility>
#include "../src/moho/LuaGameLibraries.h"
#include "../src/moho/UserOrderLua.h"
#include "../src/moho/PathDebugger.h"
#include "../src/moho/UnitPlacementLua.h"
#include "../src/moho/BuildTemplate.h"
#include "../src/moho/BuildTemplateLua.h"
#include "../src/moho/ConstructionLua.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/ObjectiveHud.h"
#include "../src/moho/UserCommandMode.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/UIFocusLua.h"
#include "../src/moho/ClientReplay.h"
#include "../src/moho/SimDriverInput.h"
#include "../src/moho/UserWorldCursor.h"
#include "../src/moho/AniPose.h"
#include <cmath>

namespace stockworld {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

// Load the shipped command mode and world event handler. The host supplies
// inactive panel imports and records the commands that would reach the HUD.
constexpr const char* ui=R"lua(
-- The rendered MAUI frame has loaded class.lua and created its native
-- bitmap class. A second Class table would invalidate that base for Button.
if not campaignGroup then doscript('/lua/system/class.lua') end
doscript('/lua/system/utils.lua')
moho=moho or {}
moho.UIWorldView=Class{}
doscript('/lua/UserSync.lua')
-- Keep the latest notifications when the full HUD and sound host are absent.
playerSync={scores={},results={}}
local play,voice=PlaySound,PlayVoice
function PlaySound(event)
    playerSync.sound=event
    if play then return play(event) end
end
function PlayVoice(event,duck)
    playerSync.voice=event
    if voice then return voice(event,duck) end
end
function UILoadingAllowPlayerReady(ready) playerSync.ready=ready end
function UpdateUIScore(index,score) playerSync.scores[index]=score end
local function checkbox()
    return {
        Disable=function(self) self.disabled=true end,
        Enable=function(self) self.disabled=false end,
        SetCheck=function(self,value) self.checked=value end,
        IsChecked=function(self) return self.checked or false end,
        SetNewTextures=function() end
    }
end
local modules={
    ['/lua/ui/uiutil.lua']={SkinnableFile=function(p) return p end,
        VK_ESCAPE=27,VK_TAB=9,VK_BACKSPACE=8,VK_PAUSE=310},
    ['/lua/maui/control.lua']={Control=Class{}},
    -- Live frames use the installed game's textdisplay.lua. A session
    -- without a renderer records the last message instead.
    ['/lua/ui/game/textdisplay.lua']=playerScreenText or {
        PrintToScreen=function(data) playerSync.text=data end,
    },
    ['/lua/maui/layouthelpers.lua']={},
    ['/lua/maui/group.lua']={},
    ['/lua/maui/grid.lua']={},
    -- Post-load transmission data is retained by the stock script. Its
    -- window and widgets are not constructed while the panel is closed.
    ['/lua/maui/itemlist.lua']={},
    ['/lua/maui/movie.lua']={},
    ['/lua/ui/game/windowmanager.lua']={},
    ['/lua/maui/checkbox.lua']={Checkbox=checkbox},
    ['/lua/maui/bitmap.lua']={},
    ['/lua/maui/button.lua']={},
    ['/lua/ui/game/gamecommon.lua']={},
    ['/lua/ui/game/tooltip.lua']={},
    ['/lua/ui/help/tooltips.lua']={},
    ['/lua/maui/slider.lua']={},
    ['/lua/maui/statusbar.lua']={},
    ['/lua/maui/dragger.lua']={},
    -- The stock SimObjectives module clears this separate legacy clock
    -- with zero after protect, research and timer objectives. Live
    -- countdown changes travel through the objective panel's timer field.
    ['/lua/ui/game/timer.lua']={
        SetTimer=function(value) playerSync.objectiveTimer=value end,
        ResetTimer=function() playerSync.objectiveTimer=0 end,
    },
    ['/lua/ui/game/ping.lua']={DisplayPing=function(value) playerSync.ping=value end},
    ['/lua/user/usercamera.lua']={
        ProcessCameraRequests=function()
            playerSync.cameras=Sync.CameraRequests
            -- OnPopulate can send overrides before the world view is
            -- registered. Update the module read by the first camera bind.
            for _,request in ipairs(Sync.CameraRequests or {}) do
                if request.Type=='CAMERA_UPDATE_DEFAULTS' then
                    import('/lua/system/CameraDefaults.lua').UpdateCurrentCameraDefaults(request.Data)
                end
            end
        end,
    },
    ['/lua/ui/game/multifunction.lua']={FocusArmyChanged=function() end},
    ['/lua/ui/game/diplomacy.lua']={
        SetAlliedVictory=function(value) playerSync.alliedVictory=value end,
    },
    ['/lua/user/usermusic.lua']={SetMusicEvent=function(value) playerSync.music=value end},
    ['/lua/ui/game/missiontext.lua']={IsHeadPlaying=function() return false end},
    ['/lua/ui/game/gameresult.lua']={
        DoGameResult=function(index,value) playerSync.results[index]=value end,
    },
    ['/lua/maui/text.lua']={},
    ['/lua/ui/game/worldview.lua']={GetWorldViews=function() return {world} end},
    ['/lua/user/userdecal.lua']={},
    ['/lua/ui/game/construction.lua']={
        DisablePauseToggle=function() end,
        NewTech=function(tech) playerSync.tech=tech end,
    },
    ['/lua/ui/uimain.lua']={StopCursorText=function() end},
    ['/lua/user/stats/achievements.lua']={},
    ['/lua/ui/game/gamemain.lua']={
        IsNISMode=function() return false end,
        OnPause=function(value) playerSync.paused=value end,
        OnResume=function() playerSync.paused=false end,
    },
}
-- With the native sound bindings installed, keep the real music module
-- and its script tasks alive for the whole match, including result cues.
if play and SetSoundEventVolume and ForkThread then
    local music=setmetatable({},{__index=_G})
    doscript('/lua/user/UserMusic.lua',music)
    local change=music.SetMusicEvent
    function music.SetMusicEvent(value)
        playerSync.music=value
        return change(value)
    end
    modules['/lua/user/usermusic.lua']=music
    modules['/lua/ui/game/gamemain.lua'].OnFocusArmyUnitDamaged=music.NotifyBattle
end
-- A rendered player supplies native controls before the first import. Let
-- buildmode and construction import one another through the same module cache.
if campaignGroup then
    modules['/lua/system/lazyvar.lua']=stockLazy
    modules['/lua/ui/game/borders.lua']={GetMapGroup=function() return campaignFrame end}
    modules['/lua/ui/game/construction.lua']=nil
    for _,path in {'ui/controls/specialgrid','maui/edit','maui/mauiutil',
                   'ui/game/unitviewdetail'} do
        modules['/lua/'..path..'.lua']={}
    end
end
function import(name)
    name=string.lower(name)
    if name=='defaultkeymap.lua' or name=='keyactions.lua' or name=='keynames.lua'
        or name=='joynames.lua' or name=='defaultjoymap.lua' then name='/lua/keymap/'..name end
    if name=='/lua/ui/game/unittext.lua' and playerUnitText then return playerUnitText end
    if name=='/lua/ui/game/chat.lua' and playerLegacyChat then return playerLegacyChat() end
    if not modules[name] then
        assert(name=='/lua/ui/game/commandmode.lua' or name=='/lua/ui/game/commandresources.lua'
            or name=='/lua/user/userupgrade.lua' or name=='/lua/user/userplayerquery.lua'
            or name=='/lua/user/prefs.lua' or name=='/lua/user/stats/statslogic.lua'
            or name=='/lua/ui/options/optionslogic.lua' or name=='/lua/ui/options/options.lua'
            or name=='/lua/keymap/keynames.lua' or name=='/lua/keymap/keymapper.lua'
            or name=='/lua/keymap/keydescriptions.lua' or name=='/lua/keymap/properkeynames.lua'
            or name=='/lua/keymap/defaultkeymap.lua' or name=='/lua/keymap/keyactions.lua'
            or name=='/lua/keymap/joynames.lua' or name=='/lua/keymap/defaultjoymap.lua'
            or name=='/lua/keymap/keycategories.lua' or name=='/lua/ui/paintsettings.lua'
            or name=='/lua/system/cameradefaults.lua'
            or name=='/lua/ui/game/strategicsettings.lua' or name=='/lua/ui/game/tracking.lua'
            or name=='/lua/ui/game/zoomslider.lua' or name=='/lua/ui/game/transmissionlog.lua'
            or name=='/lua/ui/game/selection.lua' or name=='/lua/ui/game/research/research_layout.lua'
            or name=='/lua/ui/game/avatars.lua' or name=='/lua/common/factions.lua'
            or (playerUnitText and name=='/lua/ui/game/confirmunitdestroy.lua' and not SessionIsReplay())
            or name=='/lua/ui/campaign/campaignmanager.lua' or name=='/lua/ui/dialogs/eschandler.lua'
            or name=='/lua/ui/game/buildmodedata.lua' or name=='/lua/ui/game/buildmode.lua'
            or name=='/lua/ui/game/tabs.lua' or name=='/lua/ui/game/construction.lua'
            or name=='/lua/ui/game/commands/orderstable.lua' or name=='/lua/ui/file_validation.lua'
            or name=='/lua/ui/game/orders.lua' or name=='/lua/ui/controls/worldview.lua'
            or name=='/lua/ui/game/commandgraphparams.lua' or name=='/lua/sim/game.lua'
            or name=='/lua/ui/game/commandwaypoint.lua' or name=='/lua/ui/game/commandgraph.lua',name)
        local env=setmetatable({},{__index=_G})
        modules[name]=env
        -- The direct PC HUD has no shell manager. Its BDF panels follow
        -- the same UseNewUI result as CUIManager (0xa4d970).
        if name=='/lua/ui/game/tracking.lua' and not UseNewUI then
            function env.UseNewUI() return true end
        end
        if campaignGroup and name=='/lua/ui/game/buildmode.lua' then
            -- Tutorial marker groups have their own layout adapter.
            function env.import(path)
                if string.lower(path)=='/lua/maui/group.lua' then return campaignGroup end
                return import(path)
            end
        end
        doscript(name,env)
        if name=='/lua/ui/game/avatars.lua' then
            -- The stock Period action owns its own engineer index. Preserve
            -- the existing focus observer alongside the shipped handler.
            local notify=env.FocusArmyChanged
            function env.FocusArmyChanged()
                playerSync.focus=Sync.FocusArmyChanged
                return notify()
            end
        end
    end
    return modules[name]
end
-- Command mode and campaign rally points register separate callbacks.
-- Share the game's list without replacing the session's panel services.
do
    local game=setmetatable({},{__index=_G})
    doscript('/lua/ui/game/gamemain.lua',game)
    local main=modules['/lua/ui/game/gamemain.lua']
    main.AddBeatFunction=game.AddBeatFunction
    main.RemoveBeatFunction=game.RemoveBeatFunction
    main.OnBeat=game.OnBeat
end
function IsKeyDown(k) return k=='Shift' and shift end
function IsJoystickTriggerDown() return false end
function UIIssuedCommand(command) issued=command end
world=setmetatable({},import('/lua/ui/controls/worldview.lua').WorldView)
function world:ShowPings(show) self.showPings=show end
mode=import('/lua/ui/game/commandmode.lua')
commander={}
shift=false
)lua";

struct Widget final : CScriptObject {
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};

// Console commands have process lifetime. The user view, selection and Lua
// callbacks exist for one match and must be released before its VM closes.
struct ConsoleView {
    SimConsoleContext& current=SimConsoleCommands::Get().context;
    SimConsoleContext previous=std::exchange(current,SimConsoleContext{});
    ~ConsoleView() { current=std::move(previous); }
    ConsoleView()=default;
    ConsoleView(const ConsoleView&)=delete;
    ConsoleView& operator=(const ConsoleView&)=delete;
};

// Keep the input owner and all weak UI references inside the lifetime of
// this player's Lua state. Commands reach the simulation over the local client.
struct Session {
    Sim& sim;
    freshproduction::LocalClient& client;
    MauiKeyInput keyboard;
    Moho::ui::ConstructionLuaHost construction;
    CDiskWatchHost luaWatch;
    UserLuaState state{&luaWatch};
    UserLuaConsole::Scope active{state};
    lua_State* L=state.VM().Get();
    CSimDriver driver{client.send};
    unsigned LocalSource() const {
        auto* local=client.clients.LocalClient();
        return local?local->mCommandSource:0u;
    }
    UserCommandDB db{LocalSource()};
    ConsoleView consoleView;
    SimConsoleContext& view=consoleView.current;
    UserOrderContext orders{driver,db,view};
    SessionPhase phase{11};
    SessionLaunchQueue launches{phase};
    WldSessionLua session{phase,launches};
    SessionRestartData launch;
    LuaObject scenario;
    bool allowObservers=false;
    UserFrameServices frameServices;
    UserFrameReceiver receiver;
    LuaInitGroups& groups=state.groups;
    // Destroy retained target values and their binders before the user VM.
    Moho::ui::ObjectiveHud objectives;
    WldUIBindings provider{groups};
    WldSessionBindings sessionBindings{groups,session};
    SessionCampaignBinding campaign{groups,[this] { return launch.manager.get(); }};
    stockprofile::Profile profile{groups};
    UIKeyMapBindings keyBindings{groups,UIKeyMap::Get()};
    UIClock clock;
    float syncFraction=0;
    UIClockBindings times{groups,clock};
    CategoryLuaBindings categories{groups};
    UserOrderLuaBindings bindings{groups,orders};
    PathDebuggerLuaBindings debugger{groups};
    UnitPlacementLua placement{groups,orders,*sim.mMap};
    BuildTemplateBindings templateBindings{groups,view};
    Widget widget;
    draw::Camera camera;
    UserWorldView world{orders};
    BuildTemplate buildTemplate;
    WorldOrderServices services;
    UserWorldInput input{world,services,widget};
    MauiEvent event;
    WorldCursorState cursorState;
    gpg::Vector3 initialFocus{};

    UserOrderContext& Configure() {
        RegisterGameDataBindings(L);
        Console::Get().Register(L);
        driver.mPendingSince=1;
        // The observer has no army and no authority to issue orders. A
        // spectator watching a live match is distinct from a replay viewer.
        if (db.mSource==255)
            for (unsigned i=0;i<client.clients.ClientCount();++i)
                if (dynamic_cast<CReplayClient*>(client.clients.Client(i))) {
                    launch.replay=true;
                    break;
                }
        view.army=launch.replay?~0u:0u;
        driver.mFocusArmy=client.launch?client.launch->mUnknown68:int(view.army);
        view.lua=L;view.session=&driver;
        orders.rules=sim.mRules;
        orders.paths=sim.mPathGrids;
        orders.playable=&sim.mMap->PlayableArea();
        orders.allowEndMode=[this](bool request) {
            return request && !GetUserCommandMode(L).name.empty();
        };
        return orders;
    }

    Session(Sim& worldSim,freshproduction::LocalClient& local,CUserPrefs* shared=nullptr)
        : sim(worldSim),client(local),receiver(Configure(),sim.mMap->Width(),sim.mMap->Height()),
          profile(groups,shared) {
        objectives.Register(groups);
        if (launch.replay) input.pad.thirdActive=true;
        receiver.services=&frameServices;
        frameServices.phase=&phase;
        frameServices.placement=&services;
        services.waterChecks=sim.mWaterChecks;
        if (client.launch) {
            // As in WldPlayerState, local skirmishes pass the launch flag
            // at +0x88 into the focus checks at session +0x530.
            input.selection.debugAllowed=client.launch->mUnknown88;
            launch.sources=client.launch->mCommandSources;
            scenario=LuaDecode(client.launch->mScenarioInfo,L);
            const int top=lua_gettop(L);
            if (scenario.Push() && lua_istable(L,-1)) {
                lua_getfield(L,-1,"Options");
                if (lua_istable(L,-1)) {
                    lua_getfield(L,-1,"AllowObservers");
                    allowObservers=lua_toboolean(L,-1)!=0;
                }
            }
            lua_settop(L,top);
        }
        // CWldSession's observation permission (+0x4bf) is consulted both
        // by SessionIsObservingAllowed and the focus request itself.
        input.selection.allowAfterDefeat=allowObservers;
        if (auto* source=client.clients.LocalClient()) launch.localIndex=source->mCommandSource;
        session.current=[this] {
            const bool hasArmy=receiver.Player().Army(receiver.FocusArmy())!=nullptr;
            return WldSessionLua::View{&client.clients,true,launch.replay || input.pad.thirdActive,
                                       hasArmy,input.pause.blocked,
                                       &orders,&launch,&scenario,allowObservers};
        };
    }

    RRuleGameRules* attachedRules=nullptr;
    void AttachRules() {
        Require(sim.mRules && !attachedRules,"player rules attachment");
        sim.mRules->AttachState(L);
        attachedRules=sim.mRules;
    }
    ~Session() {
        client.onFrame={};
        provider.Reset();
        if (attachedRules) attachedRules->DetachState(L);
    }

    void Attach(CScriptObject& object,const char* name) {
        const int top=lua_gettop(L);
        lua_getglobal(L,name);
        Require(object.Attach(LuaObject(L,-1)),"attaching UI object");
        lua_settop(L,top);
    }

    // The simulation copies mStopped into its frame before it adopts
    // mOthersEjected. Publish that last bit after the client step returns,
    // keeping the same simulation tick. A replay owns its own final beat.
    void DeliverStoppedFrame() {
        if (!launch.replay && sim.mStopped && !receiver.stopped) client.Advance();
    }

    void BindSpeedKeys() {
        // The stock handlers share loading and dialog checks. Keep Escape
        // and its setter together so they close over the same Lua state.
        Script(L,R"lua(
local actions=import('/lua/ui/uimain.lua')
local source=setmetatable({},{__index=_G})
function source.import(name)
    return import(name=='uiutil.lua' and '/lua/ui/uiutil.lua' or name)
end
doscript('/lua/ui/uimain.lua',source)
actions.OnApplicationResize=source.OnApplicationResize
actions.IncreaseGameSpeed=source.IncreaseGameSpeed
actions.DecreaseGameSpeed=source.DecreaseGameSpeed
actions.SetEscapeHandler=source.SetEscapeHandler
actions.EscapeHandler=source.EscapeHandler
actions.ShowEscapeDialog=source.ShowEscapeDialog
actions.OnMouseButtonPress=source.OnMouseButtonPress
actions.AddOnMouseClickedFunc=source.AddOnMouseClickedFunc
actions.RemoveOnMouseClickedFunc=source.RemoveOnMouseClickedFunc
)lua");
    }

    static constexpr int StartupTicks=10;
    struct Mission {
        std::function<void()> initialize,tick;
        std::function<UserUnit*()> commander;
        std::function<void()> beforeSync;
    };
    void Prepare(const char* setup,std::function<void(const SimFrame&)> receive={},
                 const Mission* mission=nullptr,std::function<void(lua_State*)> beforeUI={},
                 bool openingView=false) {
        clock=receiver.Clock();
        services.buildTemplate=&buildTemplate;
        receiver.Player().clients=&client.clients;
        // The first publication already has Lua Sync data.
        if (mission) mission->initialize();
        else {
            stockskirmish::BindCategories(L,[&] {
                Require(state.Get()==L && groups.core.Initialized() && groups.user.Initialized(),
                        "user script initialization");
            });
            // Match WldSessionBoot before the first UI import. The rules own
            // the session's mod list, including a saved match or replay.
            AttachRules();
            if (launch.replay) RegisterUIFocusLua(L,orders);
            if (beforeUI) beforeUI(L);
            Script(L,ui);
        }
        // The standalone player has no shell UI owner. Notify the active
        // VM after selection refresh and before the scene update.
        if (!frameServices.controllerBeat && !frameServices.ui)
            frameServices.controllerBeat=[game=UIState(UIConsole::Get(),Console::Get(),L)] {
                game.OnBeat();
            };
        BindSpeedKeys();
        BindPauseSound(L,orders);
        Script(L,"assert(type(GetActiveBuildTemplate)=='function')");
        auto tick=mission?mission->tick:std::function<void()>{};
        client.onFrame=[this,receive=std::move(receive),tick=std::move(tick),
                        beforeSync=mission?mission->beforeSync:std::function<void()>{}](const SimFrame& frame) {
            // Live OnSync runs before the clock consumes this beat. The
            // initial frame and scripted mission checks start at zero.
            if (tick) {
                if (beforeSync) beforeSync();
                receiver.ApplyAt(frame,syncFraction);
                tick();
            } else receiver.Apply(frame);
            state.Tick();
            driver.mBeat=frame.mBeat+1+client.queued;
            if (receive) receive(frame);
        };
        // Fresh PC skirmishes publish tick zero before accepting the
        // first beat, even if creating the recording failed. A saved game
        // and a replay each provide their own initial frame policy.
        if (!mission && !launch.replay && client.launch && !client.peerBeat &&
            !client.initialFrame && !client.beat && !sim.mBeat && !sim.mTick)
            client.openingFramePending=true;
        const bool restored=client.PublishRestored();
        // A playable skirmish starts with the initial publication. The
        // fixed-input fixtures start from their recorded tick-ten state.
        const bool opened=!restored && openingView && client.PublishOpening();
        if (!restored && !opened) while (sim.mTick<StartupTicks) {
            if (launch.replay) {
                // Save Replay can produce a complete file before tick ten.
                if (client.AtReplayEnd() || receiver.stopped) break;
                InputSnapshot observer;
                observer.Capture(driver);
                client.Advance(&observer);
            } else client.Advance();
        }
        profile.Initialize(L);
        Script(L,setup);
        Attach(widget,"world");
        auto* commander=mission?mission->commander():receiver.FindUnit({0});
        if (commander && commander->mQueue && !commander->mDead) {
            Attach(*commander,"commander");
            initialFocus=commander->mPosition;
        } else {
            // A team game can outlive its local commander. The first view
            // can still use the local start without selecting a teammate.
            Require((restored || mission || launch.replay) && !sim.mArmies.empty() && sim.mArmies.front(),
                    "commander missing from player frames");
            auto p=sim.mArmies.front()->GetStartPosition();
            initialFocus={p.x,sim.mMap->SurfaceHeight(p.x,p.y),p.y};
        }
        auto start=initialFocus;
        camera.SetViewport({0,0},{800,600});
        camera.SetOrthographic(100,75,1,256);
        camera.SetLookAt({start.x,start.y+60,start.z},start,{0,0,-1});
        services.map=sim.mMap;
        services.resources=sim.mResources;
        services.checkPlacement=true;
        input.selection.camera=&camera;
        input.selection.scene=&receiver.Scene();
        cursorState.receiver=&receiver;
        cursorState.viewDistance=60.f;
        event.control.Set(&widget);
        event.keyCode=1;
    }

    WorldCursor Aim(gpg::Vector3 p) {
        auto pixel=camera.Project(p);
        event.type=MET_ButtonPress;
        event.modifiers=8;
        event.x=std::lround(pixel.x);event.y=std::lround(pixel.y);
        input.UpdateCursor(cursorState,{float(event.x),float(event.y)});
        return cursorState.current;
    }

    void Select(UserUnit& unit) {
        auto cursor=Aim(unit.mPosition);
        event.keyCode=1;
        Require(cursor.target.Get()==&unit,"unit hit test");
        Require(input.Handle(event,cursor) && input.SelectionDrag(),"begin unit selection");
        event.type=MET_ButtonRelease;event.modifiers=0;
        Require(input.Handle(event,cursor) && !input.SelectionDrag(),"complete unit selection");
        Require(driver.mSelection.Contains(unit.mId.value),"unit selection did not reach driver");
    }
};
} // namespace stockworld
