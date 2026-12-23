#include "UIWorldView.h"
#include "GlyphRenderer.h"
#include "LuaUtility.h"
#include "MauiFrame.h"
#include "PlacementCache.h"
#include "PrimitiveBatch.h"
#include "UserPicking.h"
#include "WorldViewTracking.h"
#include <algorithm>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct ViewInfo final : gpg::RType {
    ViewInfo() {                                                               // 0xc1e340
        gpg::RTYPE_Register(&typeid(CUIWorldView),this,".?AVCUIWorldView@Moho@@");
    }
    void Init() override {                                                     // 0xc1e3b0, 0xc2b2f0
        mSize=sizeof(CUIWorldView);
        auto* base=gpg::RTYPE_Of<CMauiControl>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CUIWorldView"; }             // 0xc1e3d0
};

int Preference(WorldViewSession& session,const char* option,int fallback) {
    if (!session.preference) return fallback;
    const int profile=session.preference("profile.current",0);
    auto name="profile.profiles."+std::to_string(profile)+".options."+option;
    return session.preference(name.c_str(),fallback);
}

// The original skips a nil import, but returns from the constructor before
// the timer setup if the module exists and its settings table is missing.
bool LoadTable(lua_State* L,const char* path,const char* name,std::string* cue) {
    auto module=LuaImport(L,path);
    struct Restore {
        lua_State* state;
        int top;
        ~Restore() { lua_settop(state,top); }
    } restore{L,lua_gettop(L)};
    if (!module.Push() || lua_isnil(L,-1)) return true;
    if (!lua_istable(L,-1)) return false;
    lua_pushstring(L,name);
    lua_rawget(L,-2);
    if (!lua_istable(L,-1)) return false;
    auto read=[&](const char* key,auto convert) {
        lua_pushstring(L,key);
        lua_rawget(L,-2);
        if (!lua_isnil(L,-1)) convert();
        lua_pop(L,1);
    };
    auto number=[&](const char* key,float& out) {
        read(key,[&] { out=float(lua_tonumber(L,-1)); });
    };
    auto flag=[&](const char* key,bool& out) {
        read(key,[&] { out=lua_toboolean(L,-1)!=0; });
    };
    using Settings=WorldViewSettings;
    if (cue) {
        number("ui_SelectTolerance",draw::SelectTolerance);
        flag("ui_DisableCursorFixing",Settings::disableCursorFixing);
        number("ui_ExtractSnapTolerance",Settings::extractSnapTolerance);
        number("ui_ZoomLowerBound",StrategicSettings::zoomLowerBound);
        flag("cam_AllowPivot",Settings::allowPivot);
        flag("cam_AutoResetPivot",Settings::autoResetPivot);
        read("joy_ClickEvent",[&] { if (auto* text=lua_tostring(L,-1)) *cue=text; });
    } else {
        number("KeyboardPanSpeed",Settings::keyboardPanSpeed);
        number("KeyboardPanAccelerateMultiplier",Settings::keyboardPanMultiplier);
        number("KeyboardRotateSpeed",Settings::keyboardRotateSpeed);
        number("KeyboardRotateAccelerateMultiplier",Settings::keyboardRotateMultiplier);
    }
    return true;
}

WorldViewPad::Timer TimerId(UserWorldInput::Timer id) {
    using Input=UserWorldInput::Timer;
    if (id==Input::Accept) return WorldViewPad::Accept;
    if (id==Input::Context) return WorldViewPad::Context;
    return WorldViewPad::Trigger;
}

struct EndMode {
    CUIWorldView* view;
    bool operator()(bool request) const {
        return view->update.focus.AllowEndMode(view->Table().State(),request,
                                               view->session.services.controller);
    }
};
} // namespace

void CUIWorldView::RegisterReflection() {
    CMauiControl::RegisterReflection();
    static ViewInfo info;
}
gpg::RType* CUIWorldView::GetClass() const { return gpg::RTYPE_Of<CUIWorldView>(); }
gpg::RRef CUIWorldView::GetDerivedObjectRef() { return {this,GetClass()}; }

void WorldViewSession::Pause(bool state) {
    if (pauseCallback) WorldViewGestures::Pause(primary?&primary->gestures:nullptr,state);
}

void CUIWorldView::ReplaceCamera(CameraImpl* value) {
    auto* previous=camera;
    camera=value;
    if (previous) session.cameras.Remove(*previous);
}

CUIWorldView::CUIWorldView(const LuaObject& table,CMauiControl& parent,WorldViewSession& host,
                           const char* name,int depth,bool minimap,const char* track)
    : CMauiControl(table,&parent,"World View"),session(host),priority(depth),world(host.orders),
      input(world,host.services,*this,!host.orders.view.world && !_stricmp(name,"WorldCamera")),
      pad(input.stick,input.pad,layout.resetPending),
      update(host.pointer,input.mouse,pad),gestures{input},
      placement(std::make_unique<draw::PlacementCache>(host.orders)) {
    RegisterReflection();
    auto* root=dynamic_cast<CMauiFrame*>(mRootFrame);
    if (!root || !host.services.map) throw LuaRuntimeError("World view requires a frame and map");
    auto* L=table.State();
    layout.origin=layout.size={-1,-1};
    secondary=update.secondary=input.cameraMode=minimap;
    cursor.allowCommands=!minimap;
    frame=cursor.receiver=host.receiver;
    cursor.display=[this](const WorldCursor& hit) { session.current=hit; };
    input.cameraName=track;
    SetName(name);

    // ResetWorld queries this profile value but leaves the drift flag clear.
    (void)Preference(host,"reticle_drift_enable",0);
    ReplaceCamera(&host.cameras.Create(name,*host.services.map,L,host.time));
    try {
        update.primary=cursor.padFocus=orders.updateCursor=!_stricmp(name,"WorldCamera");
        if (update.primary) WorldViewTracking::Get().Attach(*camera,L);
        cursor.focused=input.mouse.inside=host.services.controller && update.primary;
        if (minimap) {
            camera->SetLOD(WorldViewSettings::defaultMiniLOD);
            camera->shake.Enable(false);
            host.mini=this;
            camera->SetExpanded(false);
        }
        host.views.Add(*this,root->GetTargetHead(),priority);
        pad.stickZoom=Preference(host,"sticky_distance_enable",1)!=1;
        mNeedsFrameUpdate=true;
        update.keys=host.keys;
        input.camera=camera;
        input.selection.camera=&camera->View();
        input.selection.capturePointer=[this](bool enabled) {
            if (mRootFrame) mRootFrame->CapturePointer(enabled);
        };
        input.pad.command=host.command;
        input.capture=[this](auto kind,const auto& event,const auto& order) { Capture(kind,event,order); };
        camera->capture=[this](bool enable) { session.pointer.Capture(this,enable); };
        camera->input.cursor=&cursor.current;
        camera->input.controller=&input.pad;
        if (!LoadInputSettings(L,input)) return;
        for (unsigned i=0;i<4;++i) if (host.newTimer)
            mTimers[i]=host.newTimer(*this,WorldViewPad::Timer(i));
        pad.restart=[this](WorldViewPad::Timer id,int ms) {
            if (mTimers[id]) mTimers[id]->Start(ms);
        };
        input.startTimer=[this](UserWorldInput::Timer id,int ms) { pad.restart(TimerId(id),ms); };
        input.stopTimer=[this](UserWorldInput::Timer id) {
            if (auto& timer=mTimers[TimerId(id)]) timer->Stop();
        };
        host.pauseCallback=true;
        if (update.primary) {
            host.primary=this;
            if (!host.orders.allowEndMode) host.orders.allowEndMode=EndMode{this};
        }
        if (host.setup) host.setup(*this);
    } catch (...) {
        Stop();
        throw;
    }
}

CUIWorldView::~CUIWorldView() { Stop(); }

void CUIWorldView::Stop() {
    for (auto& timer:mTimers) timer.reset();
    session.pauseCallback=false;
    if (session.primary==this) session.primary=nullptr;
    if (session.mini==this) session.mini=nullptr;
    auto& allowEnd=session.orders.allowEndMode;
    if (auto* action=allowEnd.target<EndMode>();action && action->view==this) allowEnd={};
    if (session.clearEconomyLabels) session.clearEconomyLabels();
    session.views.Remove(*this);
    if (mCapture && MAUI_GetDragger()==mCapture.get()) MAUI_SetDragger(mRootFrame,nullptr,nullptr);
    mCapture.reset();
    placement.reset();
    input.CloseGraph();
    input.camera=nullptr;
    ReplaceCamera(nullptr);
}

void CUIWorldView::CameraReset() {
    (void)Preference(session,"reticle_drift_enable",0);
    CurrentCamera().ResetWorld(*session.services.map);
}

void CUIWorldView::SetHidden(bool hide) { session.views.SetHidden(*this,*this,priority,hide); }

void CUIWorldView::Draw(PrimitiveBatch& batch,unsigned) {
    if (auto* glyphs=dynamic_cast<IGlyphRenderer*>(&batch)) gestures.Draw(*glyphs);
}

bool CUIWorldView::LoadInputSettings(lua_State* L,UserWorldInput& target) {
    return LoadTable(L,"/lua/ui/controls/worldview.lua","WorldViewParams",&target.pad.cue) &&
           LoadTable(L,"/lua/system/CameraDefaults.lua","CurrentCameraDefaults",nullptr);
}

void CUIWorldView::ApplyInputSettings(UserWorldInput& target) {
    using S=WorldViewSettings;
    target.stick.low=S::magnetismMinCutoff;
    target.stick.high=S::magnetismMaxCutoff;
    target.stick.proportional=S::useCameraMultiplier;
    target.stick.allowRotate=S::standardRotateEnabled;
    target.stick.invertX=S::invertXRotate;
    target.mouse.absolute=S::disableCursorFixing;
    target.mouse.resetOnExit=S::autoResetPivot;
    target.mouse.maxDistance=StrategicSettings::zoomLowerBound;
    target.mouse.allowFar=draw::defaultIndicators.freeCamera;
    target.mouse.rotateAllowed=S::allowPivot;
}

void CUIWorldView::RefreshInput() {
    input.repeater=mUsingRepeater;
    ApplyInputSettings(input);
    input.mouse.space=update.keys && update.keys->IsKeyDown(MKEY_SPACE);
    input.mouse.slow=update.keys && update.keys->IsKeyDown(MKEY_SHIFT);
    input.mouse.captured=session.pointer.active;
    input.mouse.deltaX=session.pointer.delta.x;
    input.mouse.deltaY=session.pointer.delta.y;
    camera->controller=orders.joystick=update.controller=session.services.controller;
    camera->input.allowFocusChange=orders.allowFocusChange=pad.allowFocusChange=input.selection.allowFocusChange;
    cursor.focused=input.mouse.inside;
    cursor.freeze=pad.cursorBlocked;
    input.mouse.rotated=layout.resetPending;
}

bool CUIWorldView::HandleEvent(const MauiEvent& event) {
    RefreshInput();
    if (event.type==MET_MouseEnter) cursor.focused=true;
    else if (event.type==MET_MouseExit && !update.controller) cursor.focused=false;
    bool result=input.Handle(event,cursor);
    session.pointer.delta={input.mouse.deltaX,input.mouse.deltaY};
    layout.resetPending=input.mouse.rotated;
    rotated=input.mouse.turning;
    return result;
}

void CUIWorldView::Capture(UserWorldInput::Gesture kind,const MauiEvent& event,const WorldOrderEvent& order) {
    using Gesture=UserWorldInput::Gesture;
    switch (kind) {
    case Gesture::Select:input.BeginSelection(event,order);return;
    case Gesture::SelectSimilar:input.DoubleClick(event.modifiers);return;
    case Gesture::Place:input.BeginBuild(event);return;
    case Gesture::Edit:input.BeginEdit(event,order.commandId);return;
    case Gesture::Camera:
        mCapture=std::make_unique<CMiniMapDragger>(input.cameraName,*this,session.cameras,
                                                   [this] { return &cursor.current; });
        break;
    case Gesture::Pan:
        mCapture=std::make_unique<CameraDragger>(session.pointer,*this,*camera,draw::Point2{event.x,event.y});
        break;
    }
    MAUI_SetDragger(mRootFrame,mCapture.get(),&event);
}

void CUIWorldView::OnFrame(float elapsed) {
    RefreshInput();
    update.Advance(*this,*camera,elapsed);
    rotated=input.mouse.turning;
}
void CUIWorldView::UpdateView() {
    if (target) draw::ViewportOrders{session.graphs,input.mGraph}.Prepare(*this,*target,orders);
}
void CUIWorldView::PrepareView() {
    layout.Prepare(*this,*this,cursor.current,update.primary);
}
void CUIWorldView::DrawOrders(std::uintptr_t context,float fraction,float elapsed) {
    orders.forceOrders=input.stick.rightTrigger;
    orders.suppressOrders=pad.disabled;
    if (target && frame)
        draw::ViewportOrders{session.graphs,input.mGraph}.Draw(*this,*target,orders,context,fraction,elapsed);
}
} // namespace Moho
