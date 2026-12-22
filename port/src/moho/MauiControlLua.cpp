#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include <algorithm>

namespace Moho {
namespace {
char key;
MauiControlLua* Session(lua_State* L) {
    lua_pushlightuserdata(L,&key);
    lua_rawget(L,LUA_REGISTRYINDEX);
    auto* owner=static_cast<MauiControlLua*>(lua_touserdata(L,-1));
    lua_pop(L,1);
    return owner;
}

CMauiControl& Control(lua_State* L) { return *ani_lua::Require<CMauiControl>(L); }
int Self(lua_State* L) { lua_settop(L,1);return 1; }
int Push(lua_State* L,CMauiControl* c) {
    if (!c || !c->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}
int Boolean(lua_State* L,bool value) { lua_pushboolean(L,value);return 1; }
int Number(lua_State* L,float value) { lua_pushnumber(L,value);return 1; }

int SetUsingRepeater(lua_State* L) {
    Control(L).mUsingRepeater=LuaArgument(L,2).ToBoolean();
    return 0;
}
int Destroy(lua_State* L) {
    if (auto* c=ani_lua::Require<CMauiControl>(L,true)) c->Destroy();
    return Self(L);
}
int GetParent(lua_State* L) { return Push(L,Control(L).mParent); }
int ClearChildren(lua_State* L) {
    Control(L).ClearChildren();
    return Self(L);
}
int SetParent(lua_State* L) {
    Control(L).SetParent(RequireScriptObject<CMauiControl>(L,2));
    return Self(L);
}
int DisableHitTest(lua_State* L) {
    Control(L).SetHitTestDisabled(true,LuaArgument(L,2).ToBoolean());
    return 0;
}
int EnableHitTest(lua_State* L) {
    Control(L).SetHitTestDisabled(false,LuaArgument(L,2).ToBoolean());
    return 0;
}
int IsHitTestDisabled(lua_State* L) { return Boolean(L,Control(L).IsHitTestDisabled()); }
int Hide(lua_State* L) { Control(L).SetHidden(true);return 0; }
int Show(lua_State* L) { Control(L).SetHidden(false);return 0; }
int SetHidden(lua_State* L) { Control(L).SetHidden(LuaArgument(L,2).ToBoolean());return 0; }
int IsHidden(lua_State* L) { return Boolean(L,Control(L).IsHidden()); }
int GetRenderPass(lua_State* L) { return Number(L,float(int(Control(L).mRenderPass))); }
int SetRenderPass(lua_State* L) {
    Control(L).mRenderPass=unsigned(LuaArgument(L,2).ToInteger());
    return Self(L);
}
int GetName(lua_State* L) {
    lua_pushstring(L,Control(L).mName.c_str());
    return 1;
}
int SetName(lua_State* L) {
    auto& c=Control(L);
    auto* name=LuaArgument(L,2).ToString();
    c.SetName(name?name:"");
    return Self(L);
}
int Dump(lua_State* L) { Control(L).Dump();return Self(L); }
int GetCurrentFocusControl(lua_State* L) { return Push(L,MAUI_KeyboardFocus()); }
int AcquireKeyboardFocus(lua_State* L) {
    Control(L).AcquireKeyboardFocus(LuaArgument(L,2).ToBoolean());
    return Self(L);
}
int AbandonKeyboardFocus(lua_State* L) {
    Control(L).AbandonKeyboardFocus();
    return Self(L);
}
int TakeJoystickFocus(lua_State* L) {                                         // 0x986920
    auto& c=Control(L);
    auto* old=MAUI_JoystickFocus();
    if (old!=&c) {
        MauiEvent event;
        event.x=event.y=-1;
        event.control.Set(old);
        if (old) {
            event.type=MET_MouseExit;
            old->Dispatch(event);
            c.MigrateRepeater(*old);
        }
        event.type=MET_MouseEnter;
        c.AcquireJoystickFocus();
        c.Dispatch(event);
    }
    return Self(L);
}
int NeedsFrameUpdate(lua_State* L) { return Boolean(L,Control(L).mNeedsFrameUpdate); }
int SetNeedsFrameUpdate(lua_State* L) {
    if (auto* c=ani_lua::Require<CMauiControl>(L,true))
        c->mNeedsFrameUpdate=LuaArgument(L,2).ToBoolean();
    return 0;
}
int GetRootFrame(lua_State* L) { return Push(L,Control(L).mRootFrame); }

int SetAlpha(lua_State* L) {                                                   // 0x986f20
    auto& c=Control(L);
    float alpha=LuaArgument(L,2).ToNumber();
    if (alpha<0) alpha=0;
    // Any supplied non-nil argument, including false, enables traversal.
    if (lua_isnoneornil(L,3)) c.SetAlpha(alpha);
    else for (auto* p=&c;p;p=p->Next(&c)) p->SetAlpha(alpha);
    return Self(L);
}
int SetFadeAlpha(lua_State* L) {                                                // 0x987170
    auto& c=Control(L);
    float alpha=LuaArgument(L,2).ToNumber();
    if (alpha<0) alpha=0;
    if (!LuaArgument(L,3).ToBoolean()) c.SetFadeAlpha(alpha);
    else for (auto* p=&c;p;p=p->Next(&c)) p->SetFadeAlpha(alpha);
    return Self(L);
}
int GetAlpha(lua_State* L) { return Number(L,Control(L).mAlpha); }
int GetFadeAlpha(lua_State* L) { return Number(L,Control(L).mFadeAlpha); }
int SetRotation(lua_State* L) {                                                // 0x987660
    auto& c=Control(L);
    const float angle=LuaArgument(L,2).ToNumber()*0.01745329238474369f;
    const float halfWidth=c.mWidth.Get()*.5f,x=c.mLeft.Get()+halfWidth;
    const float halfHeight=c.mHeight.Get()*.5f,y=c.mTop.Get()+halfHeight;
    c.mRotation=angle;
    c.mRotationX=lua_gettop(L)==4?LuaArgument(L,3).ToNumber():x;
    c.mRotationY=lua_gettop(L)==4?LuaArgument(L,4).ToNumber():y;
    return Self(L);
}
int GetRotationAngle(lua_State* L) { return Number(L,Control(L).mRotation*57.295780181884766f); }
int ApplyFunction(lua_State* L) {                                              // 0x984c10
    auto& c=Control(L);
    if (!LuaArgument(L,2).IsPresent()) return 0;
    auto apply=[L](CMauiControl& item) {
        lua_pushvalue(L,2);
        item.Table().PushArgument(L);
        if (lua_pcall(L,1,0,0)) lua_pop(L,1);
    };
    apply(c);
    // ApplyFunction visits the control and its immediate children only.
    for (std::size_t i=0;i<c.mChildren.size();) {
        auto* child=c.mChildren[i];
        apply(*child);
        if (i<c.mChildren.size() && c.mChildren[i]==child) ++i;
    }
    return 0;
}
int HitTest(lua_State* L) {
    return Boolean(L,Control(L).HitTest(LuaArgument(L,2).ToNumber(),LuaArgument(L,3).ToNumber()));
}
int HasJoystickFocus(lua_State* L) { return Boolean(L,MAUI_JoystickFocus()==&Control(L)); }
int GetJoystickFocus(lua_State* L) { return Push(L,MAUI_JoystickFocus()); }

using ani_lua::Invoke;
const LuaBinding methods[]{
    {"SetUsingRepeater","Control:SetUsingRepeater(true/false) -- enable handling of repeating joystick buttons",Invoke<SetUsingRepeater>},
    {"Destroy","Control:Destroy() -- destroy a control.\n",Invoke<Destroy>},
    {"GetParent","Control:GetParent() -- return the parent of this control, or nil if it doesn't have one.",Invoke<GetParent>},
    {"ClearChildren","ClearChildren()",Invoke<ClearChildren>},
    {"SetParent","Control:SetParent(newParentControl) -- change the control's parent",Invoke<SetParent>},
    {"DisableHitTest","Control:DisableHitTest([recursive]) -- hit testing will be skipped for this control",Invoke<DisableHitTest>},
    {"EnableHitTest","Control:EnableHitTest([recursive]) -- hit testing will be checked for this control",Invoke<EnableHitTest>},
    {"IsHitTestDisabled","Control:IsHitTestDisabled() -- determine if hit testing is disabled",Invoke<IsHitTestDisabled>},
    {"Hide","Control:Hide() -- stop rendering and hit testing the control",Invoke<Hide>},
    {"Show","Control:Show() -- start rendering and hit testing the control",Invoke<Show>},
    {"SetHidden","Control:SetHidden() -- set the hidden state of the control",Invoke<SetHidden>},
    {"IsHidden","Control:IsHidden() -- determine if the control is hidden",Invoke<IsHidden>},
    {"GetRenderPass","int GetRenderPass()",Invoke<GetRenderPass>},
    {"SetRenderPass","int SetRenderPass()",Invoke<SetRenderPass>},
    {"GetName","string GetName()",Invoke<GetName>},
    {"SetName","SetName(string)",Invoke<SetName>},
    {"Dump","Dump",Invoke<Dump>},
    {"GetCurrentFocusControl","GetCurrentFocusControl()",Invoke<GetCurrentFocusControl>},
    {"AcquireKeyboardFocus","AcquireKeyboardFocus(bool blocksKeyDown)",Invoke<AcquireKeyboardFocus>},
    {"AbandonKeyboardFocus","AbandonKeyboardFocus()",Invoke<AbandonKeyboardFocus>},
    {"TakeJoystickFocus","TakeJoystickFocus()",Invoke<TakeJoystickFocus>},
    {"NeedsFrameUpdate","bool NeedsFrameUpdate()",Invoke<NeedsFrameUpdate>},
    {"SetNeedsFrameUpdate","SetNeedsFrameUpdate(bool needsIt)",Invoke<SetNeedsFrameUpdate>},
    {"GetRootFrame","Frame GetRootFrame()",Invoke<GetRootFrame>},
    {"SetAlpha","SetAlpha(float, children) - Set the alpha of a given control, if children is true, also sets childrens alpha",Invoke<SetAlpha>},
    {"SetFadeAlpha","SetFadeAlpha(float, children) - Set the alpha of a given control, if children is true, also sets childrens alpha",Invoke<SetFadeAlpha>},
    {"GetAlpha","float GetAlpha()",Invoke<GetAlpha>},
    {"GetFadeAlpha","float GetFadeAlpha()",Invoke<GetFadeAlpha>},
    {"SetRotation","SetRotation(angle, [centerX, centerY]) - Rotate this control about a center point, if no center is provided it will default to the center of the control.",Invoke<SetRotation>},
    {"GetRotationAngle","float GetRotationAngle()",Invoke<GetRotationAngle>},
    {"ApplyFunction","ApplyFunction(func) - applys a function to this control and all children, function will recieve the control object as the only parameter",Invoke<ApplyFunction>},
    {"HitTest","bool HitTest(x, y) - given x,y coordinates, tells you if the control is under the coordinates",Invoke<HitTest>},
    {"HasJoystickFocus","bool HasJoystickFocus()",Invoke<HasJoystickFocus>},
};
const LuaBinding focus{"GetJoystickFocus","GetJoystickFocus() -- return the control which sees joystick input, or nil if there's no focus.",Invoke<GetJoystickFocus>};
} // namespace

LuaMetatableFactory& MauiControlLua::Factory() {
    static LuaMetatableFactory factory;                                        // 0x1577e14
    return factory;
}
MauiControlLua& MauiControlLua::Get(lua_State* state) {
    if (auto* owner=Session(state)) return *owner;
    throw LuaRuntimeError("Control owner is no longer active");
}
MauiControlLua::MauiControlLua(lua_State* L,AppWindowServices* windows)
    : mState(L),mWindowServices(windows) {
    if (Session(L)) throw LuaRuntimeError("Control owner is already active");
    CMauiControl::RegisterReflection();
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.control_methods",Factory(),"CMauiControl");
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (const auto& fn:methods)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CMauiControl",&Factory()));
    CScrLuaBinder global(groups.user,focus);
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
    lua_pushlightuserdata(L,&key);
    lua_pushlightuserdata(L,this);
    lua_rawset(L,LUA_REGISTRYINDEX);
}
std::unique_ptr<CMauiControl> MauiControlLua::Release(CMauiControl& control) {
    auto it=std::find_if(mObjects.begin(),mObjects.end(),[&](const auto& c){ return c.get()==&control; });
    if (it==mObjects.end()) return {};
    auto out=std::move(*it);
    mObjects.erase(it);
    return out;
}
void MauiControlLua::QueueDestroyed(CMauiControl& control) {
    if (!control.mRootFrame || control.mRootFrame==&control) return;
    auto* L=control.Table().State();
    auto* owner=L ? Session(L):nullptr;
    if (!owner) return;
    // 0x983dc0 inserts at the front of the root's pending list before
    // OnDestroy. Maintain the same order at the back of the owner array.
    auto& objects=owner->mObjects;
    auto it=std::find_if(objects.begin(),objects.end(),[&](const auto& c){ return c.get()==&control; });
    if (it!=objects.end()) std::rotate(it,it+1,objects.end());
}
void MauiControlLua::CollectFrame(CMauiControl& root) {
    auto* L=root.Table().State();
    auto* owner=L ? Session(L):nullptr;
    if (!owner) return;
    auto& objects=owner->mObjects;
    for (;;) {
        auto it=std::find_if(objects.rbegin(),objects.rend(),[&](const auto& c) {
            return c.get()!=&root && c->mDestroyed && c->mRootFrame==&root;
        });
        if (it==objects.rend()) break;
        auto pending=std::move(*it);
        objects.erase(it.base()-1);
    }
}
void MauiControlLua::Collect() {
    for (;;) {
        auto it=std::find_if(mObjects.rbegin(),mObjects.rend(),[](const auto& c){ return c->mDestroyed; });
        if (it==mObjects.rend()) break;
        auto pending=std::move(*it);
        mObjects.erase(it.base()-1);
    }
}
MauiControlLua::~MauiControlLua() {
    while (!mObjects.empty()) {
        auto pending=std::move(mObjects.back());
        mObjects.pop_back();
    }
    lua_pushlightuserdata(mState,&key);
    lua_pushnil(mState);
    lua_rawset(mState,LUA_REGISTRYINDEX);
}
} // namespace Moho
