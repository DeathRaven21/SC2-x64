#include "stock_play_control.h"
#include "stock_play_pause.h"
#include "stock_play_tracking.h"
#include "stock_play_pad.h"
#include "stock_objective.h"
#include "../src/moho/GameHud.h"
#include "../src/moho/HudGamepad.h"
#include "../src/moho/HudCommandScene.h"
#include "../src/moho/Joystick.h"
#include "../src/moho/GamePauseMenu.h"
#include <sstream>

namespace stockplayerhud {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

// Observe the real selection sent to the camera without creating a window.
struct Camera final : WorldCamera {
    unsigned hits=0,target=0;
    float Distance() const override { return 66.f; }
    void Orbit(float,float) override {}
    void Adjust(float) override {}
    void Pan(float,float) override {}
    void Reset() override {}
    void SetPointer(float,float) override {}
    void Zoom(float) override {}
    void SetStickStrength(float) override {}
    void CapturePointer(bool) override {}
    void FocusEntity(UserEntity* unit,float seconds) override {
        Require(unit && seconds==0,"stock engineer focus");
        target=unit->mId.value;
        ++hits;
    }
    void FocusSelection(const UserSelection& set,bool track,float range,float seconds) override {
        Require(!track && range==Distance() && seconds==0 && set.size()==1,"one world focus");
        auto* unit=set.begin()->second.Get();
        Require(unit,"builder expired before focus");
        target=unit->mId.value;
        ++hits;
    }
};

// Compare the wired PC action with the live HUD row. The Lua list has a
// separate cursor from the idle-builder button and from the gamepad.
void EngineerKeys(stockworld::Session& s,const std::vector<unsigned>& ids) {
    auto* army=s.receiver.Player().Army(s.receiver.FocusArmy());
    auto* first=s.receiver.FindUnit({ids.at(0)});
    auto* second=s.receiver.FindUnit({ids.at(1)});
    Require(army && first && second && first!=second,"idle unit setup");
    Camera camera;
    auto* previous=s.input.camera;
    s.input.camera=&camera;
    auto& keys=UIKeyMap::Get();
    keys.Clear();
    Require(keys.Initialize(s.L) && keys.Parse("Period")==VK_OEM_PERIOD,"stock Period key");
    auto press=[&](unsigned expected,unsigned count) {
        for (unsigned flags:{0u,0x40000000u}) {
            MauiKeyEvent event{MET_Char,KeycodeMSWToMaui(VK_OEM_PERIOD),VK_OEM_PERIOD,false,false,false};
            keys.HandleKey(event,flags);
        }
        std::printf("Period focus %u target %u expected %u selected %zu\n",
                    camera.hits,camera.target,expected,s.view.selected.size());
        Require(camera.hits==count && camera.target==expected && s.view.selected.size()==1 &&
                s.driver.mSelection.Contains(expected),"Period did not select the expected engineer");
    };
    press(ids[0],1);
    press(ids[1],2);
    press(ids[0],3);
    // A shrinking list falls back to its first entry. With no idle builders
    // the script must preserve selection and refrain from another focus.
    army->SetIdleEngineer(*first,false);
    press(ids[1],4);
    army->SetIdleEngineer(*second,false);
    press(ids[1],4);
    army->SetIdleEngineer(*first,true);
    army->SetIdleEngineer(*second,true);
    Script(s.L,R"lua(
local oldSync,oldFocus=Sync,playerSync.focus
Sync={FocusArmyChanged=7}
local panel=import('/lua/ui/game/avatars.lua')
assert(type(panel.GetEngineerGeneric)=='function')
panel.FocusArmyChanged()
assert(playerSync.focus==7)
Sync,playerSync.focus=oldSync,oldFocus
)lua");
    Require(!lua_gettop(s.L),"balanced engineer key stack");
    keys.Clear();
    s.input.camera=previous;
    std::puts("Period selected two idle engineers, wrapped, then handled one and zero");
}

struct KeyHost { HWND window=nullptr;bool quit=false; };
struct KeyView {
    const STIMap& map;
    CameraImpl controller{map.Width(),map.Height()};
    void Focus(float x,float z,float distance) {
        gpg::Vector3 p{x,map.SurfaceHeight(x,z),z};
        ConfigureWorldCamera(controller,map,{0,0},{float(terrainframe::width),float(terrainframe::height)},&p,distance);
    }
};

// Publish real input through the local client. The command callback runs on
// the following simulation beat, even if the renderer has not drawn again.
void ShiftMove(stockworld::Session& s) {
    KeyHost host;
    KeyView view{*s.sim.mMap};
    stockplay::PlayerControls<KeyHost,KeyView> controls{host,s,view};
    controls.BindKeys();
    auto previous=s.orders.Selected();
    auto* unit=s.receiver.FindUnit({2});
    Require(unit && unit->mQueue && !unit->mQueue->Count(),"idle Shift-M engineer");
    UserSelection selected;
    selected.try_emplace(unit,unit);
    s.orders.Select(selected,true);
    Script(s.L,R"lua(
        shiftBeats=0
        function countShiftBeat() shiftBeats=shiftBeats+1 end
        import('/lua/ui/game/gamemain.lua').AddBeatFunction(countShiftBeat)
    )lua");
    controls.Handle({WM_KEYDOWN,VK_SHIFT,0});
    controls.Handle({WM_KEYDOWN,'M',0});
    controls.Handle({WM_KEYUP,'M',0});
    Script(s.L,R"lua(
        local name, data = mode.GetCommandMode()
        assert(IsKeyDown('Shift') and name=='order' and data.name=='RULEUCC_Move')
    )lua");
    for (float dx:{12.f,16.f}) {
        auto p=unit->mPosition;
        p.x+=dx;
        p.z+=4;
        auto cursor=s.Aim(p);
        Require(cursor.valid && !cursor.target.Get(),"Shift-M ground target");
        auto action=s.world.PrimaryEvent(cursor,1);
        Require(action.kind==WorldOrderEvent::Command && action.action==RULEUCC_Move,"Shift-M click");
        s.world.Dispatch(action,s.services);
    }
    s.client.Advance();
    Script(s.L,"assert(shiftBeats==1 and mode.GetCommandMode()=='order' and not issued.Clear)");
    controls.Handle({WM_KEYUP,VK_SHIFT,0});
    Script(s.L,"assert(not IsKeyDown('Shift') and mode.GetCommandMode()=='order')");
    s.client.Advance();
    Script(s.L,R"lua(
        assert(shiftBeats==2 and not mode.GetCommandMode())
        import('/lua/ui/game/gamemain.lua').RemoveBeatFunction(countShiftBeat)
    )lua");
    s.client.Advance();
    Script(s.L,"assert(shiftBeats==2) shiftBeats,countShiftBeat=nil,nil");
    Require(unit->mQueue->Count()==2 && !host.quit,"Shift-M orders retained");
    s.orders.Select(previous,true);
    std::puts("Shift-M retained two moves and left order mode on the next beat");
}

// Use the player's WM_KEYDOWN path and the private profile. Inspect the
// actual commands received by the decoder on the next local beat.
void TimeKeys(stockworld::Session& s,ui::GameHud& hud,bool adjustable) {
    KeyHost host;
    KeyView view{*s.sim.mMap};
    stockplay::PlayerControls<KeyHost,KeyView> controls{host,s,view};
    auto& keys=UIKeyMap::Get();
    keys.Clear();
    Require(keys.Initialize(s.L) && keys.Parse("Pause")==VK_PAUSE,"PC Pause key");
    auto capture=std::make_unique<gpg::PipeStream>();
    auto* wire=capture.get();
    Require(s.client.decoder.BeginRecording(std::move(capture)),"capture local commands");
    auto press=[&](WPARAM code,bool repeat=false) {
        controls.Handle({WM_KEYDOWN,code,0});
        if (repeat) controls.Handle({WM_KEYDOWN,code,1L<<30});
        controls.Handle({WM_KEYUP,code,0});
    };
    auto speed=[&](int expected) {
        Require(!lua_gettop(s.L) && s.client.clients.GameSpeed()==(adjustable?expected:0),
                "local skirmish rate");
    };
    Script(s.L,"assert(not SessionIsReplay() and not SessionIsCampaign() and not SessionIsPaused())");
    press(VK_OEM_PLUS);speed(0);
    press(VK_OEM_MINUS);speed(0);
    press(VK_ADD,true);speed(1);
    auto phase=std::exchange(s.phase.phase,1);
    press(VK_SUBTRACT);speed(1);
    s.phase.phase=phase;
    Script(s.L,"import('/lua/ui/game/gamemain.lua').supressExitDialog=true");
    press(VK_SUBTRACT);speed(1);
    press(VK_MULTIPLY);speed(0);
    Script(s.L,"import('/lua/ui/game/gamemain.lua').supressExitDialog=nil");
    press(VK_SUBTRACT,true);speed(-1);
    press(VK_MULTIPLY);speed(0);

    bool selector=false;
    stockplay::PlayerPause clock{s,controls.paused};
    clock.Bind(hud,{},[&] { return selector; });
    auto held=[&](int depth) {
        Require(controls.paused==bool(depth) && s.input.pause.depth==depth &&
                s.input.pad.BlocksCancel()==bool(depth) && !lua_gettop(s.L),"player pause depth");
    };
    press(VK_PAUSE,true);held(1);
    Require(s.input.pause.beat==s.driver.mBeat && s.input.pad.secondActive,"pending simulation pause");
    press(VK_F10);held(2);
    Require(hud.MenuVisible() && s.session.PauseBlocked(),"menu pause guard");
    Script(s.L,"SessionTogglePause() assert(SessionIsPaused())");
    held(2);
    press(VK_F10);held(1);
    Require(!hud.MenuVisible() && !s.session.PauseBlocked(),"menu released its own hold");
    press(VK_PAUSE);held(0);
    press(VK_F10);held(1);
    press(VK_F10);held(0);
    selector=true;
    clock.Enter();
    Script(s.L,"SessionTogglePause() assert(SessionIsPaused())");
    held(1);
    clock.Leave();
    selector=false;
    held(0);
    s.input.pause.blocked=true;
    press(VK_PAUSE);held(0);
    s.input.pause.blocked=false;

    Script(s.L,R"lua(
local mapper=import('/lua/keymap/keymapper.lua')
mapper.SetUserKeyMapping('Equals','NumPlus','increase_game_speed')
mapper.SetUserKeyMapping('Minus','Pause','pause')
)lua");
    keys.Clear();
    keys.Load(s.L);
    press(VK_PAUSE);held(0);
    press(VK_ADD);speed(0);
    press(VK_OEM_PLUS,true);speed(1);
    press(VK_MULTIPLY);speed(0);
    press(VK_OEM_MINUS,true);held(1);
    Script(s.L,"SessionResume() assert(not SessionIsPaused())");
    held(0);
    Script(s.L,"import('/lua/keymap/keymapper.lua').ClearUserKeyMap()");
    keys.Clear();
    keys.Load(s.L);

    auto tick=s.sim.mTick;
    s.client.Advance();
    std::vector<int> commands;
    CMessageReader message;
    while (message.ReadNonBlocking(*wire)) {
        if (message.Type()==4 || message.Type()==5) commands.push_back(message.Type());
        message.Clear();
    }
    Require(commands==std::vector<int>{4,5,4,5,4,5,4,5} && s.sim.mTick==tick+1 &&
            s.sim.mPausedBy==-1 && !s.input.pad.secondActive,"paired pause commands and frame acknowledgment");
    std::printf("local %s speed, pause remap and nested menu returned to play\n",adjustable?"adjustable":"fixed");
}

// No HWND is opened. Only the window queue and display are omitted. The
// camera, keyboard map, HUD, scene controls and selected units are native.
void CameraKeys(stockworld::Session& s,ui::GameHud& hud) {
    KeyHost host;
    KeyView view{*s.sim.mMap};
    auto& camera=view.controller;
    const int w=int(terrainframe::width),h=int(terrainframe::height);
    view.Focus(s.initialFocus.x,s.initialFocus.z,55);
    stockplay::PlayerControls<KeyHost,KeyView> controls{host,s,view};
    controls.BindKeys();
    auto* previous=s.input.camera;
    s.input.camera=&camera;
    // WorldView resets its cursor on capture loss. Supply the single cursor
    // used by this test independently of the renderer.
    Script(s.L,R"lua(
        local cursor={resets=0}
        function cursor:Reset() self.resets=self.resets+1 end
        function GetCursor() return cursor end
    )lua");
    Require(camera.strength==1 && std::fabs(camera.controls.keyPanSpeed-.56f)<1.e-6f,"camera defaults");
    auto base=camera.goal;
    auto movement=[&] {
        auto offset=camera.goal-base;
        return float(std::hypot(offset.x,offset.z));
    };
    auto& mouse=s.input.mouse;
    auto reset=[&] {
        camera.goal=base;
        controls.keys.fill(false);
        controls.x=w/2;controls.y=h/2;
        mouse.inside=true;
        mouse.captured=false;
    };
    auto motion=[&](float amount,const char* label) {
        controls.Scroll(.05f);
        Require(std::fabs(movement()-amount)<.001f,label);
    };
    auto& keys=controls.keys;
    float step=.05f*WorldViewSettings::keyboardPanSpeed*camera.controls.keyPanSpeed*camera.Distance()/w;
    reset();keys[VK_RIGHT]=true;
    motion(step,"keyboard");
    Require(camera.goal.x>base.x,"pan right");
    reset();keys[VK_LEFT]=keys[VK_UP]=true;
    motion(step,"normalized diagonal");
    Require(camera.goal.x<base.x && camera.goal.z<base.z,"pan upper left");
    reset();keys[VK_RIGHT]=keys[VK_CONTROL]=true;
    motion(step*WorldViewSettings::keyboardPanMultiplier,"Ctrl multiplier");
    reset();keys[VK_RIGHT]=keys[VK_MENU]=true;
    motion(0,"Alt inhibition");
    reset();keys[VK_LEFT]=keys[VK_RIGHT]=true;
    motion(0,"opposed keys");
    reset();controls.x=w-1;controls.y=h-1;
    motion(step,"edge diagonal");
    Require(camera.goal.x>base.x && camera.goal.z>base.z,"pan lower right");
    reset();controls.x=1;
    motion(0,"exact edge");
    controls.x=0;mouse.inside=false;
    motion(0,"pointer outside");
    mouse.inside=mouse.captured=true;
    motion(0,"captured edge");
    mouse.captured=false;
    WorldViewSettings::screenEdgeScrollView=false;
    motion(0,"edge disabled");
    WorldViewSettings::screenEdgeScrollView=true;
    motion(step,"left edge");
    reset();keys[VK_RIGHT]=true;
    WorldViewSettings::arrowKeysScrollView=false;
    motion(0,"arrows disabled");
    WorldViewSettings::arrowKeysScrollView=true;
    s.keyboard.foreground=1;
    motion(0,"background view");
    s.keyboard.foreground=0;
    reset();keys[VK_INSERT]=true;
    auto yaw=camera.Yaw();
    controls.Scroll(.05f);
    Require(yaw!=camera.Yaw(),"Insert rotation");
    keys[VK_INSERT]=false;keys[VK_DELETE]=true;
    controls.Scroll(.05f);
    Require(std::fabs(yaw-camera.Yaw())<.001f,"Delete rotation");
    reset();
    controls.Handle({WM_MBUTTONDOWN,MK_MBUTTON,MAKELPARAM(500,300)});
    controls.Handle({WM_MOUSEMOVE,MK_MBUTTON,MAKELPARAM(600,300)});
    auto drag=100*camera.controls.panSpeed*camera.Distance()/w;
    Require(controls.middle && camera.goal.x<base.x && std::fabs(movement()-drag)<.001f,"middle drag");

    unsigned cancellations=0;
    controls.intercept=[&](stockplay::Window::Input m) {
        if (m.type==WM_CANCELMODE) ++cancellations;
        return false;
    };
    reset();
    keys[VK_RIGHT]=keys[VK_SHIFT]=keys[VK_SPACE]=true;
    mouse.space=mouse.turning=mouse.captured=true;
    mouse.deltaX=72;mouse.deltaY=-17;
    s.input.areaSelection=true;
    DialogRequest request;
    request.labels={"OK",nullptr,nullptr};
    hud.PauseDialog().Show(request);
    controls.SuspendWorld(hud.PauseDialog().IsOpen());
    controls.SuspendWorld(true);
    Require(cancellations==1 && !controls.middle && !s.input.areaSelection &&
            !keys[VK_RIGHT] && !keys[VK_SHIFT] && !keys[VK_SPACE] && !mouse.captured &&
            !mouse.space && !mouse.turning && !mouse.deltaX && !mouse.deltaY,"modal gesture cancellation");
    Script(s.L,"assert(GetCursor().resets>0)");
    controls.PanelPointer({WM_MOUSEMOVE,0,MAKELPARAM(238,177)});
    Require(controls.x==238 && controls.y==177 && mouse.inside,"modal pointer motion");
    controls.x=0;
    motion(0,"dialog edge suppression");
    hud.PauseDialog().Press(0);
    controls.SuspendWorld(hud.PauseDialog().IsOpen());
    reset();keys[VK_RIGHT]=true;
    Script(s.L,"local g=import('/lua/ui/game/gamemain.lua');g.IsNISMode=function() return true end");
    motion(0,"cinematic camera");
    Script(s.L,"local g=import('/lua/ui/game/gamemain.lua');g.IsNISMode=function() return false end");
    motion(step,"camera input recovery");
    reset();
    auto& stick=s.input.stick;
    stick.leftX=22000;
    motion(0,"inactive controller movement");
    s.services.controller=true;
    controls.x=controls.y=-300;
    mouse.inside=false;
    auto hit=controls.WorldHover(true,false);
    Require(hit && controls.HasCursor(hit),"pad world despite stale PC hover");
    s.cursorState.current.feedback.x=-1;
    controls.SampleCursor(hit);
    auto& cursor=s.cursorState.current;
    Require(cursor.valid && cursor.feedback.x==float(unsigned(s.camera.size.x)/2) &&
            cursor.feedback.y==float(unsigned(s.camera.size.y)/2) &&
            cursor.target.Get()==s.receiver.FindUnit({0}),"pad centered commander reticle");
    controls.axes.cursorBlocked=true;
    Require(!controls.WorldHover(false,false),"pad blocked cursor");
    controls.axes.cursorBlocked=false;
    s.cursorState.padFocus=false;
    Require(!controls.WorldHover(false,false),"pad focus guard");
    s.cursorState.padFocus=true;
    Require(!controls.WorldHover(false,true),"pad modal guard");
    mouse.captured=true;
    Require(!controls.WorldHover(false,false),"pad capture guard");
    mouse.captured=false;
    s.keyboard.foreground=1;
    Require(!controls.WorldHover(false,false),"pad foreground guard");
    s.keyboard.foreground=0;
    mouse.inside=true;
    controls.x=0;
    controls.y=h/2;
    controls.Scroll(.05f);
    float full=movement();
    Require(camera.controller && full>.01f && camera.goal.x>base.x,"controller pan");
    reset();
    camera.SetStickStrength(.25f);
    motion(full*.25f,"controller proportional pan");
    reset();stick.leftX=0;
    Require(camera.joyStickDead,"zoom stick neutral");
    auto zoom=camera.TargetDistance();
    stick.zoom=9000;
    controls.Scroll(.05f);
    Require(camera.TargetDistance()<zoom && !camera.joyStickDead,"controller zoom in");
    stick.zoom=-9000;
    controls.Scroll(.05f);
    Require(std::fabs(camera.TargetDistance()-zoom)<.01f,"controller zoom out");
    stick.zoom=0;
    controls.Scroll(.05f);
    Require(camera.joyStickDead,"zoom stick released");
    s.services.controller=false;
    mouse.inside=false;
    Require(!controls.HasCursor(controls.WorldHover(false,false)) &&
            !controls.WorldHover(true,false),"PC cursor restored");
    std::puts("camera reticle center focus foreground and PC handoff");
    reset();keys[VK_RIGHT]=true;
    motion(step,"keyboard after controller release");
    Require(!camera.controller && camera.strength==1,"keyboard strength restored");
    std::puts("camera controller pan zoom and keyboard handoff");
    reset();
    // A PC window message probe bracketed Home with two working keys.
    // Unlike Comma it left both the zoom and the focus unchanged.
    view.Focus(base.x+10,base.z-8,107);
    auto snapshot=[&] {
        return std::array<float,3>{camera.Focus().x,camera.Focus().z,camera.TargetDistance()};
    };
    auto beforeHome=snapshot();
    auto down=[&](WPARAM key) { controls.Handle({WM_KEYDOWN,key,0}); };
    auto up=[&](WPARAM key) { controls.Handle({WM_KEYUP,key,0}); };
    down(VK_HOME);down(VK_HOME);up(VK_HOME);
    Require(snapshot()==beforeHome && !keys[VK_HOME],"Unbound Home leaves the camera alone");
    auto selection=s.orders.Selected();
    auto* commander=s.receiver.FindUnit({0});
    Require(commander && GetUserCommandMode(s.L).name.empty(),"Home binding setup");
    UserSelection chosen;
    chosen.try_emplace(commander,commander);
    s.orders.Select(chosen,true);
    auto* marker=hud.Find("tracking_bg");
    auto* label=hud.Find("label_tracking");
    Require(marker && label && label->parent==marker && !marker->visible && !label->visible,
            "Tracking label initially hidden");
    auto toggle=[&] { down('T');up('T'); };
    {
        stockplay::PlayerTracking tracking;
        {
            ui::Element oldMarker;
            stockplay::PlayerTracking old;
            old.Bind(camera,s.L,oldMarker);
            tracking.Bind(camera,s.L,*marker);
        }
        toggle();
        Require(camera.TrackedEntity()==commander && marker->visible && label->visible,
                "T shows the PC tracking label");
        toggle();
        Require(!camera.TrackedEntity() && !marker->visible && !label->visible,
                "T releases tracking and its label");
        toggle();
        camera.FocusPosition(base,0);
        Require(!camera.TrackedEntity() && !marker->visible && !label->visible,
                "Manual focus cancels tracking");
        {
            UserEntity transient;
            UserSelection one;
            one.try_emplace(&transient,&transient);
            camera.FocusSelection(one,true,camera.Distance(),0);
            Require(marker->visible && label->visible,"Tracking transient target");
        }
        camera.AdvanceTarget(0,.1f);
        Require(!camera.TrackedEntity() && !marker->visible && !label->visible,
                "Expired camera target clears tracking");
        camera.StopTracking();
    }
    Require(!WorldViewTracking::Get().indicator && !camera.tracking.changes.First(),
            "Tracking listener released before its HUD");
    toggle();
    Require(camera.TrackedEntity()==commander && !marker->visible && !label->visible,
            "Detached HUD ignores later camera events");
    camera.StopTracking();
    std::puts("T tracking label, manual focus, expired target and listener release passed");
    Script(s.L,R"lua(
        local bindings=import('/lua/keymap/keymapper.lua').GetKeyMappings()
        assert(bindings.M and bindings.P and not bindings.Home and not bindings['Ctrl-Home'])
        IN_AddKeyMapTable({Home=bindings.M,['Ctrl-Home']=bindings.P})
    )lua");
    auto afterTracking=snapshot();
    down(VK_HOME);down(VK_HOME);up(VK_HOME);
    Require(snapshot()==afterTracking && !keys[VK_HOME],"Bound Home preserves camera position");
    Script(s.L,"local m,d=mode.GetCommandMode() assert(m=='order' and d.name=='RULEUCC_Move')");
    down(VK_CONTROL);down(VK_HOME);
    controls.Handle({WM_KEYDOWN,VK_HOME,1L<<30});
    Script(s.L,"local m,d=mode.GetCommandMode() assert(m=='order' and d.name=='RULEUCC_Patrol')");
    controls.Handle({WM_KILLFOCUS,0,0});
    Require(!keys[VK_HOME] && !keys[VK_CONTROL],"Home chord cleared on focus loss");
    up(VK_HOME);up(VK_CONTROL);
    down(VK_HOME);up(VK_HOME);
    Script(s.L,"local m,d=mode.GetCommandMode() assert(m=='order' and d.name=='RULEUCC_Move')");
    EndUserCommandMode(s.L);
    MauiSceneTarget editor;
    auto editHome=[&] {
        editor.AcquireKeyboardFocus(false);
        down(VK_HOME);up(VK_HOME);
        editor.AbandonKeyboardFocus();
        Require(snapshot()==afterTracking && GetUserCommandMode(s.L).name.empty(),"Home while editing");
    };
    editHome();
    Script(s.L,"IN_RemoveKeyMapTable({Home=true,['Ctrl-Home']=true})");
    editHome();
    controls.Handle({WM_KEYDOWN,VK_HOME,1L<<30});
    up(VK_HOME);
    Require(snapshot()==afterTracking,"Repeated Home after unbinding");
    down(VK_HOME);up(VK_HOME);
    Require(snapshot()==afterTracking && !keys[VK_HOME],"Unbound Home restored");
    s.orders.Select(selection,true);
    std::puts("Home and Ctrl-Home bindings, held key and focus loss passed");
    s.input.camera=previous;
    std::puts("camera keyboard edge drag modal release cinematic and recovery");
}

// Advance the window timers with a simulated controller. Polling, button
// history and queued dispatch still go through the production Joystick.
void ControllerTimers(UserWorldInput& input) {
    struct Device final : gpg::ial::Device {
        struct Pad final : gpg::ial::Controller {
            CONTROLLER_STATE next{};
            bool Poll() override { CopyCurrentStateToPreviousState();current_=next;return true; }
            void UpdateVibration() override {}
        };
        gpg::ial::DeviceContext context;
        Pad* pad=new Pad;
        unsigned polls=0;
        Device() { context.AddController(pad); }
        gpg::ial::DeviceContext& GetContext() override { return context; }
        std::uint32_t Status() const override { return 0; }
        std::uint32_t Poll() override { ++polls;return pad->Poll(); }
        void Refresh() override {}
    } device;
    struct TimerCamera { unsigned resets=0;void Reset(){ ++resets; } } camera;
    WorldStickState stick;
    WorldController controller;
    bool reset=false;
    WorldViewPad axes{stick,controller,reset};
    Joystick joystick(&device);
    std::vector<int> events;
    joystick.SetHandler([&](JoystickEvent& event){ events.push_back(event.type); });
    constexpr std::uint64_t base=0xfffffff0u;
    auto snap=WorldViewSettings::enableCameraSnapBack;
    WorldViewSettings::enableCameraSnapBack=true;
    {
        stockplay::PadTimers timers(joystick,input,axes,base);
        auto advance=[&](int ms) {
            timers.Advance(base+ms,camera);
            joystick.Dispatch();
        };
        auto& state=device.pad->next;
        state.connected=true;
        state.buttons[Device::Pad::A]=1;
        advance(7);
        Require(!device.polls,"controller initial poll deadline");
        advance(8);
        Require(events==std::vector<int>{Joystick::Connect,Joystick::Press},"controller initial sample");
        advance(337);
        Require(device.polls==2 && joystick.GetStatus().doubleButton==Device::Pad::A,
                "controller coalesced polls");
        advance(338);
        Require(joystick.GetStatus().doubleButton==-1,"controller double click expiry");
        advance(607);
        Require(events.size()==2,"controller held too early");
        advance(608);
        Require(events.size()==3 && events.back()==Joystick::Hold,"controller hold deadline");
        state.buttons[Device::Pad::A]=0;
        advance(616);
        Require(events.size()==4 && events.back()==Joystick::Release,"controller release");
        using Timer=UserWorldInput::Timer;
        stick.armed=stick.rightTrigger=reset=true;
        axes.restart(WorldViewPad::CameraReset,20);
        input.startTimer(Timer::Trigger,10);
        input.startTimer(Timer::Context,15);
        input.startTimer(Timer::Accept,20);
        input.stopTimer(Timer::Context);
        advance(625);
        Require(stick.armed,"controller trigger armed");
        advance(626);
        Require(!stick.armed,"controller trigger timeout");
        axes.restart(WorldViewPad::CameraReset,20);
        advance(631);
        Require(!WorldViewPad::held,"controller cancelled context");
        advance(636);
        Require(WorldViewPad::held==1 && !camera.resets,"controller accept and camera restart");
        input.startTimer(Timer::Context,4);
        advance(640);
        Require(WorldViewPad::held==2,"controller context timeout");
        advance(646);
        Require(!reset && camera.resets==1,"controller camera reset");
        input.startTimer(Timer::Accept,1);
        timers.CancelWorld();
        advance(647);
        Require(!WorldViewPad::held,"suspension cancelled pending hold");
    }
    WorldViewSettings::enableCameraSnapBack=snap;
    Require(!joystick.useJoystickInput && !axes.restart,"controller timer release");
    std::puts("controller deadlines polls double click hold trigger context and camera");
}

// The controller samples run through the same event conversion as the
// in-game frame. No system controller, timers or external device are used.
void ControllerInput(stockworld::Session& s,ui::GameHud& hud) {
    using Pad=gpg::ial::Controller;
    auto* acu=s.receiver.FindUnit({0});
    auto* engineer=s.receiver.FindUnit({1});
    Require(acu && engineer,"controller opening units");
    s.orders.Select({},true);
    auto target=s.Aim(s.initialFocus);
    Require(target.target.Get()==acu,"controller commander target");
    auto* previous=s.input.camera;
    CameraImpl camera(s.sim.mMap->Width(),s.sim.mMap->Height());
    ConfigureWorldCamera(camera,*s.sim.mMap,{0,0},{1280,720},&s.initialFocus,55);
    s.input.camera=&camera;
    s.services.controller=true;
    auto sound=std::move(s.services.sound);
    s.services.sound={};
    for (auto size:{1280,1024}) {
        ui::HudGamepad pad(s.orders,s.input,hud.Painter());
        if (!pad.Load(size,size==1280?720:576)) throw std::runtime_error("gamepad "+pad.Error());
        Pad::CONTROLLER_STATE state{};
        state.connected=true;
        bool handled=false;
        Joystick joystick;
        joystick.SetHandler([&](JoystickEvent& event) {
            handled=pad.Handle(joystick,event,s.cursorState,&s.widget);
        });
        auto send=[&](int type,int index) {
            JoystickEvent event(state);
            event.type=type;
            event.stick=event.button=event.trigger=index;
            joystick.Queue(event);
            joystick.Dispatch();
            return handled;
        };
        auto button=[&](int key,bool down) {
            state.buttons[key]=down;
            return send(down?Joystick::Press:Joystick::Release,key);
        };
        auto trigger=[&](int value) {
            state.leftTrigger.value=std::uint8_t(value);
            return send(Joystick::Trigger,0);
        };
        auto tick=[&](float elapsed=.016f) {
            if (!pad.Tick(s.receiver.tick,s.receiver.fraction,elapsed)) throw std::runtime_error(pad.Error());
        };
        auto& layout=pad.Layout();
        auto* panel=layout.panel.scene;
        auto* shortcuts=layout.commands;
        Require(panel && shortcuts && !panel->visible && !shortcuts->visible,"controller starts hidden");
        const unsigned expected=size==1280?1280:640;
        Require(unsigned(panel->width)==expected && unsigned(shortcuts->width)==expected,
                "authored controller HD and SD layout widths");
        auto* focus=panel->Find("l_abils");
        auto bound=[&](EMauiEventType type,const char* name) {
            if (focus) for (auto& entry:focus->events) {
                if (int(entry.first)!=int(type)) continue;
                for (auto& action:entry.second) if (action.name==name) return true;
            }
            return false;
        };
        Require(bound(MET_JoystickAnalogMotion,"CommandJoystickAnalogHandler") &&
                bound(MET_JoystickButtonPress,"CommandJoystickButtonHandler") &&
                bound(MET_JoystickButtonRelease,"CommandJoystickButtonHandler"),"controller event bindings");
        s.orders.Select({},true);
        tick();
        trigger(90);
        Require(!panel->visible && !layout.panel.requested,"empty controller panel");
        trigger(0);
        button(Pad::A,true);button(Pad::A,false);
        Require(s.view.selected.size()==1 && s.driver.mSelection.Contains(0) &&
                !s.input.SelectionDrag(),"controller selects commander");
        state.left={17340,-14090};
        send(Joystick::Stick,0);
        float strength=(17340.f*17340.f+14090.f*14090.f)/(32767.f*32767.f);
        Require(s.input.stick.leftX==17340 && s.input.stick.leftY==-14090 &&
                std::fabs(camera.strength-strength)<.000001f,"stick and proportional camera strength");
        state.right={24000,11200};
        send(Joystick::Stick,1);
        Require(s.input.stick.turnX && s.input.stick.zoom,"controller camera in motion");
        trigger(50);
        Require(!panel->visible,"left trigger threshold");
        trigger(51);
        tick();
        Require(panel->visible && pad.Focused(),"left trigger ability panel");
        Require(!s.input.stick.leftX && !s.input.stick.leftY && !s.input.stick.turnX &&
                !s.input.stick.zoom,"camera settled on ability focus");
        state.left=state.right={};
        send(Joystick::Stick,0);
        send(Joystick::Stick,1);
        auto& up=layout.directions[0];
        Require(up.command==RULEUCC_Guard && up.icon && up.icon->visible &&
                up.icon->style.textures[0]=="/textures/ui/common/icons/orders/360_hd_assist_u.dds" &&
                layout.directions[1].command==RULEUCC_Repair && layout.directions[6].command==RULEUCC_Stop,
                "controller guard repair and stop slots");
        // The queued press previews the action. Its depressed graphic
        // must instead follow the newest physical sample in the host.
        state.buttons[Pad::Up]=1;
        JoystickEvent preview(state);
        preview.type=Joystick::Press;
        preview.button=Pad::Up;
        joystick.Queue(preview);
        state.buttons[Pad::Up]=0;
        joystick.Dispatch();
        tick();
        auto* caption=panel->Find("label_abil_name");
        Require(caption && caption->visible && up.icon->buttonState==0 &&
                up.flash && !up.flash->visible,"preview uses queued event and live button state");
        button(Pad::Up,true);
        tick();
        Require(caption->visible && caption->style.text=="Guard/Assist","controller preview label");
        Require(up.icon->buttonState==2 && up.flash && up.flash->visible,"controller pressed effect");
        button(Pad::Up,false);
        tick();
        auto order=GetUserCommandMode(s.L);
        Require(up.icon->buttonState==0 && !up.flash->visible && layout.hovered==RULEUCC_Guard &&
                order.name=="order","controller command release");
        // The panel tick reads live trigger pressure even if the focus
        // handler received an earlier queued sample this frame.
        JoystickEvent queued(state);
        queued.type=Joystick::Trigger;
        queued.trigger=0;
        joystick.Queue(queued);
        state.leftTrigger.value=0;
        joystick.Dispatch();
        tick();
        Require(!panel->visible && !layout.panel.requested && !pad.Focused(),"trigger release closes");
        button(Pad::B,true);button(Pad::B,false);
        Require(GetUserCommandMode(s.L).name.empty(),"controller cancel order");
        button(Pad::Up,true);
        Require(shortcuts->visible && GetUserCommandMode(s.L).name=="order",
                "world shortcut patrol");
        button(Pad::Up,false);
        tick(10.f);
        Require(!shortcuts->visible,"shortcut fade");
        button(Pad::B,true);button(Pad::B,false);
        state.left={15000,0};
        s.services.controller=false;
        Require(!send(Joystick::Stick,0) && !s.input.stick.leftX,"inactive pad event ignored");
        s.services.controller=true;
        send(Joystick::Stick,0);
        pad.Suspend(true);
        Require(!s.input.stick.leftX && !s.input.stick.leftY &&
                !send(Joystick::Stick,0),"suspended axis release");
        pad.Suspend(false);
        send(Joystick::Stick,0);
        Require(s.input.stick.leftX==15000,"controller resume");
        state.left={};
        state.connected=false;
        send(Joystick::Disconnect,0);
        Require(!s.input.stick.leftX && !s.input.stick.leftY && !pad.Focused(),"disconnected pad release");
    }
    s.services.controller=false;
    s.services.sound=std::move(sound);
    s.input.camera=previous;
    std::puts("controller HD SD selection trigger assignments preview and release");
}

void MinimapProfiles(lua_State* L,ui::GameHud& hud) {
    auto check=[&](bool shown) {
        auto* image=hud.Find("map_image");
        auto r=image->rect;
        auto* hit=hud.At((r.x0+r.x1)/2,(r.y0+r.y1)/2);
        Require(hud.MapVisible()==shown && image->visible==shown &&
                hud.Find("bg_maximized")->visible==shown && hud.Find("bg_minimized")->visible!=shown &&
                hud.Find("b_minimap")->visible && hud.Find("minimap_minmax_arrow")->rotation==0 &&
                hit==(shown?image:nullptr),"Minimap groups, arrow and world hit");
    };
    auto load=[&](const CUserPrefs* prefs,bool shown) {
        if (!hud.Load(L,1366,768,true,prefs)) throw std::runtime_error(hud.Error());
        check(shown);
    };
    auto read=[](CUserPrefs& prefs,const std::string& source) {
        ScriptState vm;
        Require(!vm.Run(source,"@minimap-profile"),"Read synthetic minimap profile");
        lua_getglobal(vm.Get(),"profile");
        prefs.WriteObject("profile",LuaObject(vm.Get(),-1));
        lua_pop(vm.Get(),1);
    };
    auto text=[](const CUserPrefs& prefs) {
        std::ostringstream out;
        prefs.WriteText(out);
        return out.str();
    };
    CUserPrefs prefs;
    load(nullptr,true);
    load(&prefs,false);
    hud.ToggleMap();
    check(true);
    Require(!prefs.SavePending() && text(prefs).empty(),"Transient minimap toggle");
    prefs.WriteBool("profile.profiles[0].stratview",true);
    load(&prefs,true);
    // The bracketed field read by HudTop is distinct from the numeric Lua index.
    read(prefs,"profile={current=1,profiles={{stratview=true},{stratview=false}}}");
    load(&prefs,false);
    prefs.WriteInt("profile.current",2);
    prefs.WriteBool("profile.profiles[2].stratview",true);
    prefs.RequestSave();
    auto saved=text(prefs);
    load(&prefs,true);
    hud.ToggleMap();
    check(false);
    Require(prefs.SavePending() && text(prefs)==saved,"Minimap preserves pending profile");
    CUserPrefs restored;
    read(restored,saved);
    load(&restored,true);
    restored.WriteInt("profile.current",1);
    load(&restored,false);
    std::puts("PC minimap default, visibility, profile reload and transient toggle passed");
}

void Play(Sim& sim,freshproduction::LocalClient& client,bool adjustable) {
    LuaInitGroups groups;
    ui::GamePauseBinding binding(groups);
    stockworld::Session s(sim,client);
    s.Prepare("");
    stockobjective::Assets assets;
    ui::GameHud hud(assets);
    Camera camera;
    binding.menu=&hud.PauseMenu();
    groups.user.Apply(s.L);
    MinimapProfiles(s.L,hud);
    auto load=[&] {
        if (!hud.Load(s.L,1366,768,true,&s.profile.data)) throw std::runtime_error(hud.Error());
        Require(!hud.MapVisible(),"Fresh match profile starts minimized");
    };
    auto update=[&] {
        if (!hud.Update(s.orders,s.receiver,false,0.f,.1f,&s.services))
            throw std::runtime_error("HUD update "+hud.Error());
    };
    auto control=[&](const std::string& name) {
        auto* item=hud.Find(name.c_str());
        if (!item) throw std::runtime_error("Missing HUD widget "+name);
        return item;
    };
    load();
    update();
    TimeKeys(s,hud,adjustable);
    update();

    for (auto name:{"acu","eng","land","air","sea","special"}) {
        auto* button=control(std::string("btn_")+name);
        auto* icon=control(std::string("icon_")+name);
        auto& ids=hud.BuildersFor(*button);
        Require(button->enabled==!ids.empty(),"button availability");
        Require(icon->style.textures[0].find("/textures/ui/common/icons/hud/units/")==0,"builder icon");
        if (ids.empty()) {
            hud.GoToBuilder(*button,camera);
            Require(!camera.hits,"disabled slot changed camera");
        }
    }
    auto* commander=control("btn_acu");
    auto* engineer=control("btn_eng");
    Require(hud.BuildersFor(*commander)==std::vector<unsigned>{0},"quick select commander");
    Require(control("icon_acu")->style.textures[0]=="/textures/ui/common/icons/hud/units/uul0001.dds",
            "UEF commander icon");
    hud.GoToBuilder(*commander,camera);
    Require(camera.hits==1 && !camera.target && s.driver.mSelection.Contains(0),"ACU selected");

    // The PC opening chooses engineer 1, then 2. A mouse click must not
    // advance the separate keyboard cursor used by EngineerKeys below.
    auto ids=hud.BuildersFor(*engineer);
    Require(ids==std::vector<unsigned>{1,2},"opening engineer order");
    for (unsigned i=0;i<3;++i) {
        auto id=ids[i%2];
        hud.GoToBuilder(*engineer,camera);
        Require(camera.hits==i+2 && camera.target==id && s.driver.mSelection.Contains(id),"next engineer");
        client.Advance();
        update();
    }
    std::puts("idle builders commander and two engineers wrapped");
    EngineerKeys(s,ids);

    auto selectAll=[&] {
        UserSelection all;
        for (auto id:{0u,1u,2u}) {
            auto* unit=s.receiver.FindUnit({id});
            Require(unit,"opening unit");
            all.try_emplace(unit,unit);
        }
        s.orders.Select(all,true);
        update();
        Require(hud.SelectionVisible() && !hud.ProductionVisible(),"mixed selection visible");
        Require(hud.Groups().GroupCount()==2,"mixed groups");
    };
    auto engineerGroup=[&] {
        auto& slots=hud.Groups().Slots();
        auto& action=slots[slots[0].count==2 ? 0 : 1];
        Require(action.control && action.control->enabled && action.count==2,"engineer slot");
        auto& r=action.control->rect;
        int x=(r.x0+r.x1)/2,y=(r.y0+r.y1)/2;
        auto hit=hud.Groups().Hit(x,y);
        Require(hit.control==action.control && hud.OnSelection(x,y),"hit selection");
        hud.Groups().Hover(hit);
        Require(hud.Groups().Tooltip()==hit.unit,"group tooltip");
        return hit;
    };
    selectAll();
    Require(hud.SelectGroup(engineerGroup()),"primary group click");
    auto& selected=s.driver.mSelection;
    Require(selected.Contains(1) && selected.Contains(2) && !selected.Contains(0),"engineers selected");
    update();
    Require(hud.Groups().GroupCount()==1 && hud.SelectionVisible() && !hud.ProductionVisible(),
            "paired engineers");
    selectAll();
    auto previous=engineerGroup();
    Require(hud.SelectGroup(previous,true),"secondary group click");
    Require(!selected.Contains(1) && !selected.Contains(2) && selected.Contains(0),"commander retained");
    update();
    Require(!hud.SelectGroup(previous) && !hud.Groups().Tooltip() &&
            !hud.SelectionVisible() && hud.ProductionVisible(),"stale selection and new production");
    std::puts("selection groups pair selected and excluded");

    // Record menu requests locally without opening files or ending the match.
    auto& pause=hud.PauseHost();
    unsigned opens=0,closes=0,restarts=0,ends=0,saves=0,loads=0;
    pause.pause=[&]{++opens;};
    pause.resume=[&]{++closes;};
    pause.confirmedExit=[&]{++ends;};
    pause.confirmedRestart=[&]{++restarts;};
    pause.files=[&](bool loading,bool campaign) {
        Require(!hud.MenuVisible() && campaign==pause.campaign,"file request after resume");
        ++(loading?loads:saves);
    };
    auto press=[&](const char* key,int code=1) {
        auto* e=control(key);
        Require(e->enabled && e->visible,key);
        auto route=e->events.find(hud.ConfirmingExit()?7:22);
        Require(route!=e->events.end(),"authored action");
        for (auto& action:route->second) hud.HandleMenu(*e,action,code);
    };
    auto prompt=[&] {
        Require(hud.ConfirmingExit() && hud.PauseDialog().IsOpen(),"confirmation open");
        auto text=control("t_dialog")->style.text;
        Require(text.size()>18 && text.find("<LOC")==std::string::npos,"localized pause prompt");
        return text;
    };
    hud.ShowMenu(true);
    hud.ShowMenu(true);
    Require(opens==1 && hud.MenuVisible() && hud.PauseMenu().Requested(),"pause menu opened once");
    press("b_resume",3);
    Require(!closes && hud.MenuVisible(),"ignore right-click");
    press("b_resume");
    Require(closes==1 && !hud.MenuVisible(),"resume");
    Script(s.L,"UIToggleMainMenu()");
    press("b_save");
    hud.ShowMenu(true);
    press("b_load");
    Require(opens==3 && closes==3 && saves==1 && loads==1,"save and load requests");
    hud.ShowMenu(true);
    press("b_restart");
    auto restart=prompt();
    press("b_2_2");
    Require(!hud.ConfirmingExit() && !restarts && hud.MenuVisible(),"decline restart");
    press("b_restart");
    press("b_1_2");
    Require(restarts==1 && !hud.ConfirmingExit(),"confirm restart");
    press("b_quit");
    auto leave=prompt();
    hud.ConfirmExit(false);
    Require(!ends && !hud.PauseDialog().IsOpen(),"cancel quit");
    pause.campaign=true;
    press("b_quit");
    Require(prompt()!=leave && restart!=leave,"campaign and skirmish confirmation text");
    press("b_1_2");
    Require(ends==1 && !hud.ConfirmingExit(),"confirm exit");
    hud.ShowMenu(false);
    Require(opens==closes,"paired pauses");
    pause.scenarioName="SC2_TUT_001";
    hud.ShowMenu(true);
    Require(!control("b_save")->enabled && control("b_load")->enabled,"tutorial save disabled");
    hud.ShowMenu(false);
    pause.scenarioName.clear();
    pause.campaign=false;
    std::puts("pause save load restart end and tutorial restriction");

    ShiftMove(s);
    while (sim.mTick<45) { client.Advance();update(); }
    load();
    Require(control("b_save")->enabled,"reloaded save button");
    Script(s.L,"UIToggleMainMenu()");
    press("b_resume");
    Require(opens==closes && !hud.MenuVisible(),"reloaded callbacks");
    // The PC runs the lighting callback before each of these voice threads.
    // The real army brain must still enqueue both sounds on a PC without LEDs.
    Script(s.L,R"lua(
        local voice = PlayVoice
        warningCalls = {}
        function PlayVoice(name, duck)
            assert(duck)
            warningCalls[name] = (warningCalls[name] or 0) + 1
            return voice(name, duck)
        end
        restoreVoice = function() PlayVoice = voice end
    )lua");
    Script(sim.mLua,R"lua(
        local player = ArmyBrains[GetFocusArmy()]
        local other = ArmyBrains[2]
        assert(player == ArmyBrains[1] and player.VOTable)
        other:OnPlayCommanderUnderAttackVO()
        assert(not other.VOTable or not other.VOTable.OnCommanderUnderAttackVO)
        player:OnPlayCommanderUnderAttackVO()
        player:NuclearLaunchDetected()
        local vo = player.VOTable
        assert(vo.OnCommanderUnderAttackVO and vo.NuclearLaunchDetected)
        player:OnPlayCommanderUnderAttackVO()
        player:NuclearLaunchDetected()
    )lua");
    while (sim.mTick<80) { client.Advance();update(); }
    Script(sim.mLua,R"lua(
        local vo = ArmyBrains[1].VOTable
        assert(vo.OnCommanderUnderAttackVO and not vo.NuclearLaunchDetected)
    )lua");
    Script(s.L,R"lua(
        restoreVoice()
        assert(warningCalls['SC2/VOC/COMPUTER/VOC_COMPUTER_ACU_Attack_010'] == 1)
        assert(warningCalls['SC2/VOC/COMPUTER/VOC_COMPUTER_Strategic_Launch_Detected_010'] == 1)
        restoreVoice, warningCalls = nil, nil
    )lua");
    std::puts("commander and nuclear warnings queued once with independent cooldowns");
    ControllerTimers(s.input);
    ControllerInput(s,hud);
    CameraKeys(s,hud);
    Require(!lua_gettop(s.L) && assets.requests,"HUD script stack and texture requests");
    binding.menu=nullptr;
    std::printf("stockplayerhud passed with %u texture requests\n",assets.requests);
}
} // namespace stockplayerhud

int main(int argc,char** argv) {
    const bool adjustable=argc==3 && std::string(argv[2])=="adjustable";
    if (argc!=2 && !adjustable) return 2;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    try {
        Moho::UserUnit::RegisterReflection();
        stockskirmish::Match match;
        match.settings["GameSpeed"]="adjustable";
        auto play=[&](auto& sim,auto& client) { stockplayerhud::Play(sim,client,adjustable); };
        return stockskirmish::Run(false,play,argv[1],nullptr,nullptr,true,adjustable?&match:nullptr);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"Stock player HUD failed at %s\n",e.what());
        return 1;
    }
}
