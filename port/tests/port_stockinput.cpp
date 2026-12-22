#include "../src/moho/DiskBootstrap.h"
#include "stock_skirmish_native.h"
#include "stock_ui_preferences.h"
#include "stock_world_input.h"
#include "stock_build_input.h"
#include "stock_route_input.h"
#include "stock_patrol_input.h"
#include "../src/moho/CommandLine.h"
#include "../src/moho/CameraImpl.h"
#include "../src/moho/DrawCull.h"
#include "../src/moho/SpatialTree.h"
#include "../src/moho/LuaGameLibraries.h"
#include "../src/moho/UserOrderLua.h"
#include "../src/moho/UserFrame.h"
#include "../src/moho/UserCommandMode.h"
#include "../src/moho/UserWorldInput.h"
#include "../src/moho/StrategicView.h"
#include "../src/moho/CommandFeedback.h"
#include "../src/moho/AniPose.h"

namespace stockinput {
using namespace Moho;
using stockskirmish::Require;
using stockskirmish::Script;

// Drive a local AI long enough to transfer repeated score updates and
// one-shot notifications. No renderer, OS input or sound host is needed.
void SyncFrames(Sim& sim,freshproduction::LocalClient& client) {
    stockworld::Session session(sim,client);
    auto& hud=session.objectives;
    Require(hud.items.empty() && hud.notifications.empty(),"new session objective state");
    unsigned received=0,payloads=0;
    session.Prepare("",[&](const SimFrame& frame) {
        ++received;
        if (!frame.mSync.empty()) ++payloads;
        Require(!lua_gettop(session.L),"stack after frame Sync");
    });
    Script(session.L,R"lua(
local clients=GetSessionClients()
assert(WorldIsPlaying() and not WorldIsLoading())
assert(#clients==1 and clients[1]['local'] and clients[1].name=='local')
local sources=SessionGetCommandSourceNames()
assert(#sources==1 and sources[1]=='Player 1' and SessionGetLocalCommandSource()==1)
assert(type(SessionGetScenarioInfo().map)=='string' and SessionIsActive())
assert(not SessionIsPaused() and not SessionIsGameOver() and not SessionIsReplay())
assert(type(GetGameSpeed())=='number')
assert(type(OnSync)=='function' and type(Sync)=='table' and type(PreviousSync)=='table')
assert(type(UnitData)=='table')
local previous=OnSync
syncCount=0
function OnSync()
    previous()
    syncCount=syncCount+1
end
)lua");
    unsigned before=payloads;
    while (!sim.mStopped && sim.mTick<1600) client.Advance();
    client.onFrame={};
    Require(sim.mTick==1600 && payloads>before && !lua_gettop(session.L),"Sync frame progression");
    auto assertion="assert(syncCount=="+std::to_string(payloads-before)+")";
    Script(session.L,assertion.c_str());
    Script(session.L,R"lua(
assert(playerSync.music and playerSync.cameras)
assert(type(playerSync.scores[1])=='number' and type(playerSync.scores[2])=='number')
assert(WorldIsPlaying() and GetSessionClients()[1].connected)
)lua");
    Require(hud.items.empty() && hud.notifications.empty(),"unexpected skirmish objective");
    // Exercise the supplied OnSync after the live frame count has been checked.
    // Restore Sync and retain a target through session teardown.
    Script(session.L,R"lua(
local saved=Sync
Sync={
    UnitData={},ReleaseIds={},
    ObjectivesTable={test={type='Primary', title='Locate', targets={{Type='Position', Value={7,8,9}}}}},
    ObjectivesUpdateTable={
        {tag='test',updateField='progress',updateData='(1/1)'},
        {tag='test',updateField='complete',updateData='complete'}
    }
}
OnSync()
Sync=saved
)lua");
    Require(hud.items.size()==1 && hud.items[0]->type=="primary" &&
            hud.items[0]->progress=="(1/1)" && hud.items[0]->complete=="complete" &&
            hud.items[0]->targets.at(0).value.State()==session.L &&
            hud.notifications.size()==2 && hud.notifications.front()==hud.items[0].get() &&
            hud.notifications.back()==hud.items[0].get() && !lua_gettop(session.L),
            "mission objective transfer through UserSync");
    std::printf("sync frames %u payloads %u clients %u\n",received,payloads,client.clients.ClientCount());
}

// Run the shipped command module and its marker resources without opening
// a window. The host records feedback and supplies the inactive panels.
constexpr const char* uiInit=R"lua(
doscript('/lua/system/class.lua')
doscript('/lua/system/utils.lua')
moho=moho or {}
moho.UIWorldView=Class{}
unit={}
issued={}
markers={}
local function discard() end
local function checkbox()
    return {
        Disable=function(self) self.disabled=true end,
        Enable=function(self) self.disabled=false end,
        IsChecked=function(self) return false end,
        SetNewTextures=discard,
    }
end
local modules={
    ['/lua/ui/uiutil.lua']={SkinnableFile=function(p) return p end},
    ['/lua/maui/grid.lua']={},
    ['/lua/maui/checkbox.lua']={Checkbox=checkbox},
    ['/lua/ui/game/gamecommon.lua']={},
    ['/lua/ui/game/tooltip.lua']={},
    ['/lua/ui/help/tooltips.lua']={},
    ['/lua/keymap/defaultKeyMap.lua']={defaultKeyMap={}},
    ['/lua/maui/layouthelpers.lua']={},
    ['/lua/maui/control.lua']={Control=Class{}},
    ['/lua/maui/bitmap.lua']={},
    ['/lua/maui/button.lua']={},
    ['/lua/maui/group.lua']={},
    ['/lua/maui/dragger.lua']={},
    ['/lua/ui/game/ping.lua']={},
    ['/lua/ui/game/worldview.lua']={},
    ['/lua/user/UserDecal.lua']={},
    ['/lua/ui/game/construction.lua']={DisablePauseToggle=discard,EnablePauseToggle=discard},
    ['/lua/ui/uimain.lua']={StopCursorText=function() end},
    ['/lua/user/stats/achievements.lua']={},
    ['/lua/ui/game/gamemain.lua']={AddBeatFunction=function(f) OnBeat=f end},
}
function import(name)
    if not modules[name] then name=string.lower(name) end
    if not modules[name] then
        assert(name=='/lua/ui/game/commandmode.lua' or name=='/lua/ui/game/commandresources.lua'
            or name=='/lua/user/prefs.lua' or name=='/lua/user/stats/statslogic.lua'
            or name=='/lua/ui/options/optionslogic.lua' or name=='/lua/ui/options/options.lua'
            or name=='/lua/ui/game/orders.lua' or name=='/lua/ui/controls/worldview.lua',name)
        local env=setmetatable({},{__index=_G})
        modules[name]=env
        doscript(name,env)
    end
    return modules[name]
end
shift=false
function IsKeyDown(key) return key=='Shift' and shift end
function IsJoystickTriggerDown() return false end
local cursor={resets=0}
function cursor:SetTexture(...) self.texture={...} end
function cursor:Reset() self.resets=self.resets+1 self.texture=nil end
function GetCursor() return cursor end
function ClearBuildTemplates() end
UIEnableStrategicView(true)
local issue=UIIssuedCommand
function UIIssuedCommand(c)
    issue(c)
    table.insert(issued,c)
end
local addMarker=AddCommandFeedbackBlip
function AddCommandFeedbackBlip(b,life)
    local id=addMarker(b,life)
    assert(life==0.7)
    table.insert(markers,b)
    assert(id==#markers)
    return id
end
world=setmetatable({},import('/lua/ui/controls/worldview.lua').WorldView)
assert(world.HandleEvent)
mode=import('/lua/ui/game/commandmode.lua')
assert(OnBeat and mode.GetCommandMode)
-- Renderless order panel. The shipped script assigns slot, enabled state
-- and OnClick for each order, including the selected unit's Move button.
local panel=import('/lua/ui/game/orders.lua')
local grid={
    DestroyAllItems=discard,DestroyItem=discard,EndBatch=discard,
    GetDimensions=function() return 4,3 end,
    SetItem=function(self,item,col,row) self[(row-1)*4+col]=item end,
}
panel.controls.orderButtonGrid=grid
panel.controls.bg={}
categories={}
function EntityCategoryFilterDown() return false end
function GetFireState() return 0 end
function unit:GetBlueprint() return commander end
function unit:IsAbilityEnabled() return false end
function checkFeedback(index,kind,clear)
    assert(#issued==index and #markers==index)
    local order=issued[index]
    assert(order.CommandType==kind and order.Clear==clear)
    assert(order.Units[1]==unit and not order.Units[2])
    assert(order.Target.Type=='Position')
    for i=1,3 do assert(markers[index].Position[i]==order.Target.Position[i]) end
    assert(markers[index].BlueprintId=='/props/markers/commands/move/move_prop.bp')
    assert(not mode.GetCommandMode())
end
function chooseMove()
    assert(not mode.GetCommandMode())
    local selected=GetSelectedUnits()
    local available,toggles=GetUnitCommandData(selected)
    panel.SetAvailableOrders(available,toggles,selected)
    local b=grid[1]
    assert(b and b._order=='RULEUCC_Move' and b.disabled==false)
    b:OnClick({})
    local command,data=mode.GetCommandMode()
    assert(command=='order' and data.name=='RULEUCC_Move')
end
)lua";

struct Widget final : CScriptObject {
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<CScriptObject>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};

void Attach(lua_State* L,CScriptObject& obj,const char* name) {
    const int top=lua_gettop(L);
    lua_getglobal(L,name);
    Require(obj.Attach(LuaObject(L,-1)),"UI script attachment");
    lua_settop(L,top); // Attach can leave a first-use registry lookup on the stack.
}

void Play(Sim& sim,freshproduction::LocalClient& client) {
    auto& actor=stockskirmish::Actor(sim,0);
    ScriptState ui;
    auto* L=ui.Get();
    RegisterGameDataBindings(L);
    CSimDriver driver(client.send);
    driver.mPendingSince=1;
    UserCommandDB db(0);
    SimConsoleContext view;
    view.army=0;
    view.lua=L;
    view.session=&driver;
    UserOrderContext orders(driver,db,view);
    orders.rules=sim.mRules;
    // The UI only asks the stock module to cancel an active mode.
    orders.allowEndMode=[&](bool requested) {
        return requested && !GetUserCommandMode(L).name.empty();
    };
    orders.paths=sim.mPathGrids;
    orders.playable=&sim.mMap->PlayableArea();
    UserFrameReceiver receiver(orders,sim.mMap->Width(),sim.mMap->Height());
    receiver.Player().clients=&client.clients;
    client.onFrame=[&](const SimFrame& frame) {
        receiver.Apply(frame);
        driver.mBeat=frame.mBeat+1;
    };
    for (int i=0;i<10;++i) client.Advance();
    auto* visible=receiver.FindUnit({0});
    Require(visible && visible->mBlueprint && visible->mQueue && visible->mPoses[1],
            "commander missing from player frames");
    Require(receiver.FindUnit({1}) && receiver.FindUnit({2}) && !receiver.FindUnit({0x100000}),
            "initial player visibility");
    Require(receiver.Player().armies.size()==2 && !receiver.Player().Army(0)->mResearch.empty(),
            "player research definitions");
    auto& unit=*visible;
    auto start=unit.mPosition,goal=start;
    goal.x+=8;
    goal.y=float(sim.mMap->TerrainHeight(goal.x,goal.z));
    LuaInitGroups groups;
    stockprofile::Profile profile(groups);
    UserOrderLuaBindings bindings(groups,orders);
    CategoryLuaBindings categories(groups);
    StrategicView strategy(&orders);
    StrategicLayer front,back;
    strategy.foreground=&front;
    strategy.background=&back;
    StrategicViewLuaBindings strategicBindings(groups,strategy);
    CommandFeedback feedback(ResourceManager::Get());
    feedback.rules=sim.mRules;
    CommandFeedbackLuaBindings feedbackBindings(groups,feedback);
    stockskirmish::BindCategories(L,[&] { groups.core.Apply(L); });
    groups.user.Apply(L);
    lua_newtable(L);
    lua_setglobal(L,"__blueprints");
    Require(unit.mBlueprint->GetLuaObject(L).Push(),"copy commander blueprint into UI");
    lua_setglobal(L,"commander");
    Script(L,uiInit);
    profile.Initialize(L);
    Require(strategy.Active(),"enable strategic view");
    Widget widget;
    Attach(L,widget,"world");
    Attach(L,unit,"unit");
    Script(L,"engineer1={} engineer2={}");
    Attach(L,*receiver.FindUnit({1}),"engineer1");
    Attach(L,*receiver.FindUnit({2}),"engineer2");
    Require(!lua_gettop(L),"stack after unit advance");

    UserWorldView world(orders);
    world.mCheckPath=true;
    WorldOrderServices services;
    const char* args[]{"local","/reverserightclickmode"};
    CommandLine options(2,args);
    services.map=sim.mMap;
    CameraImpl controller(sim.mMap->Width(),sim.mMap->Height());
    controller.playable=sim.mMap->PlayableArea();
    controller.distance=60;
    controller.SetTargetDistance(60);
    auto& camera=controller.View();
    controller.SetViewport({0,0},{800,600});
    camera.SetOrthographic(100,75,1,256);
    camera.SetLookAt({start.x,start.y+60,start.z},start,{0,0,-1});
    auto& scene=receiver.Scene();
    UserWorldInput input(world,services,widget);
    input.camera=&controller;
    input.selection.camera=&camera;
    input.selection.scene=&scene;
    input.selection.visibleEntities=[&] { return receiver.Visible(camera); };
    input.selection.bounds=[&](const UserUnit& selected,draw::Box3f& box) {
        return receiver.ModelBounds(selected,box);
    };
    controller.tracking.bounds=input.selection.bounds;
    controller.tracking.terrain=sim.mMap;
    controller.tracking.pose=[&](const UserEntity& entity,float fraction,int bone) {
        return receiver.Interpolate(entity,fraction,bone);
    };
    controller.tracking.setCursor=[&](gpg::Vector3 position) { view.cursor=position; };
    auto point=[&](int x,int y) {
        const draw::Point2 screen{float(x),float(y)};
        auto ray=camera.ScreenRay(screen);
        WorldCursor cursor;
        cursor.valid=true;
        cursor.position=sim.mMap->TraceHeightField(ray);
        cursor.feedback={screen.x,screen.y,0};
        cursor.target.Set(receiver.Pick(camera,screen,controller.Distance()));
        orders.SetWorldCursor(cursor.position,cursor.target.Get());
        return cursor;
    };
    draw::Camera inclined;
    inclined.SetViewport({0,0},{1280,720});
    inclined.SetFPS(1280.f/720.f);
    inclined.SetLookAt(start+gpg::Vector3{10.f,24.f,18.f},start,{0,1,0});
    for (unsigned id:{0u,1u,2u}) {
        const auto& item=receiver.Entries().at(id);
        auto center=camera.Project(item.object->mPosition);
        Require(item.data.mScmResource && item.bounds.high.x>item.bounds.low.x &&
                item.bounds.high.z>item.bounds.low.z,"starting unit model footprint");
        Require(point(std::lround(center.x),std::lround(center.y)).target.Get()==item.object.get(),
                "starting unit hit test");
        auto projected=inclined.Project(item.object->mPosition);
        Require(receiver.Pick(inclined,projected,32.f)==item.object.get(),"angled unit hit test");
    }
    MauiEvent event;
    event.control.Set(&widget);
    auto boxSelect=[&](bool shift) {
        // The two engineers start apart from the commander. Bracket both
        // projected centers and exercise the complete captured mouse gesture.
        auto a=camera.Project(receiver.FindUnit({1})->mPosition);
        auto b=camera.Project(receiver.FindUnit({2})->mPosition);
        event.x=std::lround(std::min(a.x,b.x))-18;
        event.y=std::lround(std::min(a.y,b.y))-18;
        event.type=MET_ButtonPress;
        event.keyCode=1;
        event.modifiers=8|unsigned(shift);
        Require(input.Handle(event,point(event.x,event.y)) && input.SelectionDrag(),
                "begin engineer box selection");
        event.x=std::lround(std::max(a.x,b.x))+18;
        event.y=std::lround(std::max(a.y,b.y))+18;
        event.type=MET_MouseMotion;
        Require(input.Handle(event,point(event.x,event.y)) && input.SelectionDrag()->Dragging() &&
                input.SelectionDrag()->Highlights().size()==2,"engineer selection highlights");
        event.type=MET_ButtonRelease;
        event.modifiers=unsigned(shift);
        Require(input.Handle(event,point(event.x,event.y)) && !input.SelectionDrag(),
                "release engineer selection");
    };
    boxSelect(false);
    Require(driver.mSelection.Contains(1) && driver.mSelection.Contains(2) &&
            !driver.mSelection.Contains(0) && orders.Selected().size()==2,"box selected engineers");
    Script(L,R"lua(
        local pair=GetSelectedUnits()
        assert(#pair==2 and pair[1]~=pair[2])
        for _,u in ipairs(pair) do assert(u==engineer1 or u==engineer2) end
    )lua");
    boxSelect(true);
    Require(!driver.mSelection.Contains(1) && !driver.mSelection.Contains(2) &&
            orders.Selected().empty(),"shift drag release engineers");
    Require(!lua_gettop(L),"stack after box selection");
    auto engineerClick=[&](int modifiers) {
        auto target=camera.Project(receiver.FindUnit({1})->mPosition);
        event.x=std::lround(target.x);
        event.y=std::lround(target.y);
        event.type=MET_ButtonPress;
        event.keyCode=1;
        event.modifiers=8|modifiers;
        auto hit=point(event.x,event.y);
        Require(input.Handle(event,hit) && input.SelectionDrag(),"press engineer");
        event.type=MET_ButtonRelease;
        event.modifiers=modifiers;
        Require(input.Handle(event,hit) && !input.SelectionDrag(),"release engineer");
    };
    engineerClick(2);
    Require(driver.mSelection.Contains(1) && driver.mSelection.Contains(2) &&
            orders.Selected().size()==2,"control-click matching engineers");
    engineerClick(3);
    Require(orders.Selected().empty(),"shift-control remove matching engineers");
    engineerClick(0);
    Require(driver.mSelection.Contains(1) && orders.Selected().size()==1,"single engineer click");
    event.type=MET_ButtonDClick;
    event.modifiers=8;
    Require(input.Handle(event,point(event.x,event.y)) && !input.SelectionDrag() &&
            driver.mSelection.Contains(1) && driver.mSelection.Contains(2) &&
            orders.Selected().size()==2,"double-click visible engineers");
    event.type=MET_ButtonRelease;
    event.modifiers=0;
    input.Handle(event,point(event.x,event.y));
    std::puts("selection box 2 shift 0 control 2 shift-control 0 single 1 double 2");
    event.type=MET_ButtonPress;
    auto screen=camera.Project(start);
    event.x=std::lround(screen.x);event.y=std::lround(screen.y);
    event.keyCode=1;event.modifiers=8;
    auto cursor=point(event.x,event.y);
    Require(cursor.target.Get()==&unit,"commander hit test");
    Require(input.Handle(event,cursor) && input.SelectionDrag(),"begin selection");
    event.type=MET_ButtonRelease;
    event.modifiers=0;
    Require(input.Handle(event,cursor) && !input.SelectionDrag(),"finish selection");
    Require(driver.mSelection.Contains(unit.mId.value),"driver selection");
    Require(!lua_gettop(L),"stack after selection");
    Script(L,"assert(GetSelectedUnits()[1]==unit and not GetSelectedUnits()[2])");

    enum class Input { Queue, Button, Context };
    auto move=[&](Input inputType,gpg::Vector3 destination) {
        // Each 180-beat leg outlasts the command ID pool's 99-period delay.
        Require(db.mIds.mNextId==0 && !db.Find(0),"previous command ID still reserved");
        constexpr int id=0;
        const bool context=inputType!=Input::Button,append=inputType==Input::Queue;
        services.options=context?nullptr:&options;
        auto commandType=context?UNITCOMMAND_FormMove:UNITCOMMAND_Move;
        auto from=unit.mPosition;
        feedback.tick=client.beat;
        event.type=MET_ButtonPress;
        screen=camera.Project(destination);
        event.x=std::lround(screen.x);event.y=std::lround(screen.y);
        cursor=point(event.x,event.y);
        Require(!cursor.target.Get() &&
                std::hypot(cursor.position.x-destination.x,cursor.position.z-destination.z)<.1f,
                "terrain hit test");
        if (context) {
            Script(L,append?"assert(not mode.GetCommandMode());shift=true":"assert(not mode.GetCommandMode())");
            // The stock EndCommandMode writes modeData.isCancel even with
            // no active command. Observe this order at the native boundary.
            int notifications=0;
            if (!append) orders.onIssued=[&](const UserOrderContext::Units& list,const SUnitCommand& cmd,bool clear) {
                Require(clear && list.size()==1 && list[0]==&unit && cmd.mId==id &&
                        cmd.mType==commandType,"right-click notification");
                ++notifications;
            };
            event.keyCode=3;event.modifiers=append?33:32;
            Require(!input.Handle(event,cursor) && !db.Find(id),"premature right-click order");
            auto& action=input.context.event;
            Require(action.kind==WorldOrderEvent::Command && action.action==RULEUCC_Move,
                    "invalid context action");
            event.type=MET_ButtonRelease;
            event.modifiers=append?1:0;
            Require(!input.Handle(event,cursor),"right-click release");
            if (append) Script(L,"checkFeedback(1,'FormMove',false);OnBeat()");
            else Require(notifications==1,"missing right-click notification");
            orders.onIssued={};
        } else {
            Require(world.CanMove(),"unit cannot move");
            Script(L,"chooseMove();shift=false");
            event.keyCode=1;event.modifiers=8;
            Require(input.Handle(event,cursor),"Move click");
            Require(input.primary.event.kind==WorldOrderEvent::Command &&
                    input.primary.event.action==RULEUCC_Move,"explicit Move action");
            event.type=MET_ButtonRelease;
            event.modifiers=0;
            Require(!input.Handle(event,cursor),"Move release");
            Script(L,"checkFeedback(2,'Move',true);OnBeat()");
        }
        if (!context || append) {
            Require(feedback.Markers().size()==1,"missing command marker");
            const auto& marker=feedback.Markers().front();
            Require(marker.mesh && marker.pose && marker.pose->mUserAnims.size()==1 &&
                    marker.age==0 && marker.duration==.7f && marker.lifetimeTicks==7 &&
                    marker.createdAt==unsigned(client.beat),"move marker pose");
            Require(std::hypot(marker.position.x-cursor.position.x,marker.position.z-cursor.position.z)<.1f,
                    "marker position");
        }
        auto* predicted=db.Find(id);
        Require(predicted && unit.mQueue->Last()==predicted && predicted->Contains(unit) &&
                predicted->Type()==commandType,"move prediction");
        Require(actor.mCommandQueue && !actor.mCommandQueue->Front(),"unexpected order before dispatch");
        Require(!lua_gettop(L),"stack after issuing");
        bool queued=false,confirmed=false;
        for (int i=0;i<180;++i) {
            client.Advance();
            feedback.Advance(.1f);
            Require(receiver.tick==sim.mTick && receiver.beat+1==client.beat &&
                    receiver.FindUnit({0})==&unit,"player clock or commander identity");
            auto received=unit.mPosition,actual=actor.GetPosition();
            Require(std::hypot(received.x-actual.x,received.z-actual.z)<.001f,"stale player position");
            if (auto* order=unit.mQueue->First(); order && !order->mPending) {
                Require(order==db.Find(id) && order->mConstant.mId==id &&
                        order->Type()==commandType && order->Contains(unit),"incorrect command acknowledgement");
                confirmed=true;
            }
            if (i==7) Require(feedback.Markers().empty(),"marker expiry");
            if (auto* front=actor.mCommandQueue->Front()) {
                Require(front->mConstant.mId==id && front->mVariable.mType==commandType,
                        "decoded move order");
                queued=true;
            }
        }
        auto p=unit.mPosition;
        Require(queued && actor.mCommandQueue && !actor.mCommandQueue->Front(),"move queue");
        Require(confirmed && !unit.mQueue->First() && !db.Find(id),"missing confirmation or retirement");
        Require(std::hypot(destination.x-p.x,destination.z-p.z)<.5f,"commander move target");
        std::printf("%s %s order %d from %.9g %.9g to %.9g %.9g tick %d\n",
            append?"shift-right":context?"right-click":"move-button",unit.mBlueprint->mBlueprintId.c_str(),
            id,from.x,from.z,p.x,p.z,sim.mTick);
        auto at=camera.Project(p);
        Require(point(std::lround(at.x),std::lround(at.y)).target.Get()==&unit,
                "moved commander hit test");
    };
    move(Input::Queue,goal);
    move(Input::Button,start);
    move(Input::Context,goal);
    controller.SetAngles(3.14159274f,0);
    controller.goal=unit.mPosition;
    unsigned picks=0;
    auto advanceCamera=[&](int frames) {
        for (int frame=0;frame<frames;++frame) {
            controller.AdvanceMouse(*sim.mMap,1.f/60);
            controller.RefreshView();
            auto at=controller.Project(unit.mPosition);
            Require(std::isfinite(at.x) && std::isfinite(at.y) &&
                    receiver.Pick(camera,at,controller.Distance())==&unit,"perspective commander pick");
            ++picks;
        }
    };
    advanceCamera(1);
    auto before=controller.Focus();
    float beforeWheel=controller.Distance();
    event.x=420;event.y=280;
    event.keyCode=0;event.modifiers=0;
    event.type=MET_WheelRotation;
    event.wheelRotation=event.wheelDelta=120;
    Require(input.Handle(event,point(event.x,event.y)) &&
            controller.pointer.x==420 && controller.pointer.y==280 &&
            controller.TargetDistance()>45 && controller.TargetDistance()<46 &&
            controller.Distance()==beforeWheel,"wheel did not set camera target");
    advanceCamera(1);
    Require(controller.Distance()<beforeWheel && controller.Distance()>controller.TargetDistance(),
            "zoom interpolation");
    advanceCamera(59);
    float close=controller.Distance();
    Require(std::fabs(close-controller.TargetDistance())<.001f && controller.Focus().x>before.x,
            "cursor zoom focus");
    event.wheelRotation=-120;
    Require(input.Handle(event,point(event.x,event.y)) &&
            std::fabs(controller.TargetDistance()-60.f)<.001f,"reverse wheel");
    advanceCamera(60);
    Require(std::fabs(controller.Distance()-60)<.001f,"zoom out");
    float originalYaw=controller.Yaw(),originalPitch=controller.Pitch();
    input.mouse.space=true;
    input.mouse.absolute=true;
    event.type=MET_MouseEnter;
    input.Handle(event,point(event.x,event.y));
    event.type=MET_MouseMotion;
    Require(input.Handle(event,point(event.x,event.y)) && input.mouse.turning,"start orbit");
    event.x+=40;event.y+=20;
    Require(input.Handle(event,point(event.x,event.y)) && input.mouse.rotated &&
            controller.Rotated() && controller.Yaw()<originalYaw-.3f && controller.Pitch()>originalPitch+.15f,"rotate view");
    advanceCamera(1);
    input.mouse.space=false;
    Require(input.Handle(event,point(event.x,event.y)) && !input.mouse.captured &&
            controller.resetting,"release orbit");
    advanceCamera(30);
    Require(!controller.Rotated() && !controller.resetting &&
            controller.Yaw()==originalYaw && controller.Pitch()==originalPitch,"orbit reset");
    std::printf("camera zoom %.6g back %.6g orbit reset picks %u\n",close,controller.Distance(),picks);
    Script(L,"assert(GetCursor().resets>0 and not GetCursor().texture)");
    float now=0;
    controller.tracking.clock=[&]{ return now; };
    Script(L,"UISelectAndZoomTo(unit,0.25);assert(GetSelectedUnits()[1]==unit)");
    Require(controller.mode==1 && controller.tracking.duration==.25f &&
            !controller.tracking.complete.mSet,"commander zoom start");
    now=.125f;
    controller.Advance(*sim.mMap,.5f,.125f);
    Require(controller.mode==1 && !controller.tracking.complete.mSet,"commander zoom midpoint");
    now=.25f;
    controller.Advance(*sim.mMap,1,.125f);
    Require(controller.mode==0 && controller.tracking.complete.mSet &&
            controller.Distance()==controller.TargetDistance(),"commander zoom completion");
    controller.FocusSelection(orders.Selected(),true,60,.25f);
    now=.375f;
    controller.Advance(*sim.mMap,.5f,.125f);
    const auto midpoint=receiver.Interpolate(unit,.5f).position;
    Require(controller.TrackedEntity()==&unit && controller.goal.x==midpoint.x &&
            controller.goal.y==midpoint.y && controller.goal.z==midpoint.z,"commander follow");
    now=.5f;
    controller.Advance(*sim.mMap,1,.125f);
    Require(controller.tracking.complete.mSet && controller.TrackedEntity()==&unit &&
            controller.Distance()==60,"commander follow completion");
    controller.StopTracking();
    controller.tracking.clock={};
    client.onFrame={};
    // Human commanders with ENGINEER send their order event without
    // creating a strategic-view group. Ordinary units are covered in worldclump.
    Require(orders.armies.at(0)->mPersonality=="Human" && unit.HasCategory(sim.mRules,"ENGINEER") &&
            !strategy.Eligible(unit) && strategy.Clumps().empty(),"strategic commander filter");
}
} // namespace stockinput

int main(int argc,char** argv) {
    try {
        Moho::UserUnit::RegisterReflection();
        if (argc==2 && !std::strcmp(argv[1],"--build"))
            return stockskirmish::Run(false,stockbuild::Run);
        if (argc==2 && !std::strcmp(argv[1],"--route"))
            return stockskirmish::Run(false,stockroute::Run);
        if (argc==2 && !std::strcmp(argv[1],"--patrol"))
            return stockskirmish::Run(false,stockpatrol::Run);
        if (argc==2 && !std::strcmp(argv[1],"--sync"))
            return stockskirmish::Run(true,stockinput::SyncFrames);
        if (argc!=1) return 2;
        return stockskirmish::Run(false,stockinput::Play);
    } catch (const std::exception& e) {
        std::fprintf(stderr,"stock input failed: %s\n",e.what());
        return 1;
    }
}
