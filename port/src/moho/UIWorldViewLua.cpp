#include "UIWorldViewLua.h"
#include "UIWorldView.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "LuaVectors.h"
#include "DrawBox.h"
#include "DrawCull.h"
#include "LifeBars.h"
#include <limits>

namespace Moho {
namespace {
WorldViewSession& Session(lua_State* L) {
    return *static_cast<WorldViewSession*>(LuaBindingContext(L));
}
CUIWorldView& View(lua_State* L) { return *ani_lua::Require<CUIWorldView>(L); } // 0xc2b540
int Self(lua_State* L) { lua_settop(L,1);return 1; }
int Nil(lua_State* L) { lua_pushnil(L);return 1; }

int Init(lua_State* L) {                                                       // 0xc28b60
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    const int count=lua_gettop(L);
    if (count==5 && LuaArgument(L,5).ToBoolean()) return 0;
    // Only the six-argument form consumes a tracking camera and minimap flag.
    const bool mini=count==6 && LuaArgument(L,5).ToBoolean();
    const char* track=count==6?LuaArgument(L,6).ToString():"";
    const float depth=LuaArgument(L,4).ToNumber();
    const int priority=depth>=-0x1p31f && depth<0x1p31f?int(depth):std::numeric_limits<int>::min();
    const char* name=LuaArgument(L,3).ToString();
    if (!name || !track) throw LuaRuntimeError("Expected camera name");
    auto& view=MauiControlLua::Get(L).Create<CUIWorldView>(LuaObject(L,1),*parent,
                                                          Session(L),name,priority,mini,track);
    view.OnInit();
    return Self(L);
}
int CameraReset(lua_State* L) {                                                // 0xc28eb0
    View(L).CameraReset();
    return Self(L);
}
int GetsGlobalCameraCommands(lua_State* L) {                                    // 0xc29020
    auto& v=View(L);
    v.update.keyboard=LuaArgument(L,2).ToBoolean();
    return Self(L);
}
int Pathable(lua_State* L) {
    lua_pushboolean(L,View(L).world.CanMove());
    return 1;
}
template<bool joystick> int Order(lua_State* L) {                              // 0xc29190, 0xc29340
    auto& s=Session(L);
    if (!s.current.valid) return Nil(L);
    UserWorldView view(s.orders);
    auto event=joystick?view.SecondaryEvent(s.current,0):view.ContextEvent(s.current,0,s.services,false);
    if (event.kind!=WorldOrderEvent::Command) return Nil(L);
    auto ref=gpg::REF_Make(&event.action);
    lua_pushstring(L,ref.mType->GetLexical(ref).c_str());
    return 1;
}
int HasHighlightCommand(lua_State* L) {
    lua_pushboolean(L,Session(L).current.hoveredCommand!=~0u);
    return 1;
}
int EnteringSelectionWheel(lua_State* L) {                                     // 0xc295c0
    auto& v=View(L);
    v.gestures.Hide(v.session.panel);
    return Self(L);
}
int SelectionWheelDismissed(lua_State* L) {                                    // 0xc29710
    auto& v=View(L);
    v.gestures.Show(v.session.panel);
    return Self(L);
}
int ShowConvertToPatrolCursor(lua_State* L) {
    lua_pushboolean(L,View(L).ShowConvertToPatrolCursor());
    return 1;
}

// Neither input-lock entry writes a flag in the Windows build.
int UnlockInput(lua_State* L) { (void)View(L);return 0; }                        // 0xc299b0
int LockInput(lua_State* L) { (void)View(L);return 0; }                          // 0xc29ae0
int IsInputLocked(lua_State* L) {                                              // 0xc29c10
    (void)View(L);
    lua_pushboolean(L,0);
    return 1;
}
int SetHighlightEnabled(lua_State* L) {                                        // 0xc29d60
    auto& v=View(L);
    v.SetHighlightEnabled(LuaArgument(L,2).ToBoolean());
    return 0;
}
int ZoomScale(lua_State* L) {                                                 // 0xc29eb0
    auto& v=View(L);
    if (auto* c=v.camera) {
        const float y=LuaArgument(L,3).ToNumber();
        c->SetPointer(LuaArgument(L,2).ToNumber(),y);
        const float delta=LuaArgument(L,5).ToNumber();
        c->controller=v.session.services.controller;
        c->Zoom(LuaArgument(L,4).ToNumber()/delta);
    }
    return 0;
}
int GetScreenPos(lua_State* L) {                                              // 0xc2a110
    auto& v=View(L);
    auto& unit=*RequireScriptObject<UserUnit>(L,2);
    const auto& eye=v.Projection();
    auto& bounds=v.input.selection.bounds;
    draw::Box3f box;
    if (!bounds || !bounds(unit,box) || !draw::Visible(eye.world,draw::Enclose(box))) return Nil(L);
    // The mesh supplies visibility. The IUnit position supplies the point to
    // project, with separate view and projection steps before pixel rounding.
    const auto local=draw::ProjectPoint(eye.matrices.view,unit.mPosition);
    const auto p=draw::ToScreen(draw::ProjectPoint(eye.matrices.projection,local),eye.size);
    if (p.x<0 || p.x>eye.size.x || p.y<0 || p.y>eye.size.y) return Nil(L);
    SCR_VectorObject(L,p).PushArgument(L);
    return 1;
}
int UnProject(lua_State* L) {                                                 // 0xc2a3f0
    auto& v=View(L);
    if (!v.camera) return Nil(L);
    const auto pos=SCR_ReadVector2(LuaObject(L,2));
    SCR_VectorObject(L,v.camera->ScreenToWorld(pos,true)).PushArgument(L);
    return 1;
}
int Project(lua_State* L) {                                                   // 0xc2a660
    auto& v=View(L);
    if (!v.camera) return Nil(L);
    const auto& eye=v.camera->View();
    const auto p=draw::ProjectPoint(eye.matrices.viewProjection,SCR_ReadVector3(LuaObject(L,2)));
    const float h=v.mHeight.Get(),w=v.mWidth.Get();
    const draw::Point2 screen{(p.x+1.f)*w*.5f,(p.y+1.f)*(-h)*.5f+h};
    SCR_VectorObject(L,screen).PushArgument(L);
    return 1;
}
int EnableResourceRendering(lua_State* L) {                                    // 0xc2a970
    auto& v=View(L);
    v.EnableResourceRendering(LuaArgument(L,2).ToBoolean());
    return 0;
}
int IsResourceRenderingEnabled(lua_State* L) {                                 // 0xc2aac0
    lua_pushboolean(L,View(L).IsResourceRenderingEnabled());
    return 1;
}
int SetSimIsEnding(lua_State* L) {                                             // 0xc2ac10
    View(L).SetSimIsEnding();
    return 0;
}
int IsSimEnding(lua_State* L) {                                                // 0xc2ad60
    lua_pushboolean(L,View(L).IsSimEnding());
    return 1;
}
int SetMFDMovieIsPlaying(lua_State* L) {                                       // 0xc2aeb0
    auto& v=View(L);
    v.SetMFDMovieIsPlaying(LuaArgument(L,2).ToBoolean());
    return 0;
}

using ani_lua::Invoke;
const LuaBinding unproject{"UnProject","VECTOR3 UnProject(self,VECTOR2)",Invoke<UnProject>};
const LuaBinding methods[]{
    {"UICheckSelectionPathableState","UICheckSelectionPathableState - returns true if the selected units can path to the cursor location",Invoke<Pathable>},
    {"__init","moho.UIWorldView:__init(parent_control, cameraName, depth, isMiniMap, trackCamera)",Invoke<Init>},
    {"CameraReset","moho.UIWorldView:Reset()",Invoke<CameraReset>},
    {"GetsGlobalCameraCommands","moho.UIWorldView:GetsGlobalCameraCommands(bool getsCommands)",Invoke<GetsGlobalCameraCommands>},
    {"GetRightMouseButtonOrder","string moho.UIWorldView:GetRightMouseButtonOrder()",Invoke<Order<false>>},
    {"GetJoystickAButtonOrder","string moho.UIWorldView:GetJoystickAButtonOrder()",Invoke<Order<true>>},
    {"HasHighlightCommand","bool moho.UIWorldView:HasHighlightCommand()",Invoke<HasHighlightCommand>},
    {"EnteringSelectionWheel","moho.UIWorldView:EnteringSelectionWheel()",Invoke<EnteringSelectionWheel>},
    {"SelectionWheelDismissed","moho.UIWorldView:SelectionWheelDismissed()",Invoke<SelectionWheelDismissed>},
    {"ShowConvertToPatrolCursor","bool moho.UIWorldView:ShowConvertToPatrolCursor()",Invoke<ShowConvertToPatrolCursor>},
    {"UnlockInput","UnlockInput(camera)",Invoke<UnlockInput>},
    {"LockInput","LockInput(camera)",Invoke<LockInput>},
    {"IsInputLocked","IsInputLocked(camera)",Invoke<IsInputLocked>},
    {"SetHighlightEnabled","SetHighlightEnabled(bool)",Invoke<SetHighlightEnabled>},
    {"ZoomScale","ZoomScale(x, y, wheelRot, wheelDelta) - cause the world to zoom based on wheel rotation event",Invoke<ZoomScale>},
    {"GetScreenPos","(vector2f|nil) = GetScreenPos(unit)",Invoke<GetScreenPos>},
    {"Project","VECTOR2 Project(self,VECTOR3) - given a point in world space, projects the point to control space",Invoke<Project>},
    {"EnableResourceRendering","EnableResourceRendering(bool)",Invoke<EnableResourceRendering>},
    {"IsResourceRenderingEnabled","bool IsResourceRenderingEnabled()",Invoke<IsResourceRenderingEnabled>},
    {"SetSimIsEnding","SetSimIsEnding()",Invoke<SetSimIsEnding>},
    {"IsSimEnding","bool IsSimEnding()",Invoke<IsSimEnding>},
    {"SetMFDMovieIsPlaying","SetMFDMovieIsPlaying()",Invoke<SetMFDMovieIsPlaying>},
};
} // namespace

LuaMetatableFactory& MAUI_WorldViewFactory() {
    static LuaMetatableFactory factory;                                         // 0x1577f1c
    return factory;
}
void MAUI_RegisterWorldViewMethods(lua_State* L,WorldViewSession& session) {
    CUIWorldView::RegisterReflection();
    auto& factory=MAUI_WorldViewFactory();
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.UIWorldView",factory,"CUIWorldView");
    CScrLuaBaseClassSpec parent(groups.user,factory,MauiControlLua::Factory(),
                                "CUIWorldView","derived from CMauiControl");
    // UnProject takes the view as its first argument but is registered globally.
    CScrLuaBinder global(groups.user,unproject,"<global>");
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (auto& fn:methods)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CUIWorldView",&factory,&session));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
