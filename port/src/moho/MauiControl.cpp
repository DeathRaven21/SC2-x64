#include "MauiControl.h"
#include "MauiControlLua.h"
#include "MauiFrameInput.h"
#include "SerializedEnum.h"
#include "gpg/Log.h"
#include <algorithm>
#include <limits>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
ScopedWeakPtr<CScriptObject> keyboard,joystick;
MauiSceneTarget* sceneKeyboard=nullptr;
bool blocksKeyDown=true;

struct CMauiControlTypeInfo final : gpg::RType {
    CMauiControlTypeInfo() {                                                   // 0x983350
        gpg::RTYPE_Register(&typeid(CMauiControl),this,".?AVCMauiControl@Moho@@");
    }
    void Init() override {                                                    // 0x9833b0, 0x988710
        mSize=sizeof(CMauiControl);
        auto* base=gpg::RTYPE_Of<CScriptObject>();
        AddBase({base->GetName(),base,0});
        Finish();
    }
    const char* GetName() const override { return "CMauiControl"; }            // 0x9833d0
};

void LayoutVariable(const LuaObject& table,const char* key,const MauiLazyVar& var) {
    auto* L=table.State();
    table.Push();
    if (!var.Object().Push()) lua_pushnil(L);
    lua_setfield(L,-2,key);
    lua_pop(L,1);
}

std::uint32_t AlphaMask(long double alpha) {
    // FISTP truncates the negative product to a signed qword. The mask uses
    // only its low byte, including the zero byte of the invalid result.
    const long double n=alpha*-255.L;
    auto byte=n>=-0x1p63L && n<0x1p63L ? std::uint32_t(std::int64_t(n)):0u;
    return 0x00ffffffu-(byte<<24);
}

void Notify(CScriptObject& object,const char* method,const LuaObject& arg={}) {
    std::vector<LuaObject> unused;
    object.Call(method,unused,arg);
}

bool OnHide(CScriptObject& object,bool hidden) {                               // 0x988790, 0x989560
    auto* L=object.Table().State();
    lua_pushboolean(L,hidden);
    LuaObject arg(L,-1);
    lua_pop(L,1);
    std::vector<LuaObject> result;
    if (!object.Call("OnHide",result,arg) || result.empty() || !result[0].Push()) return false;
    const bool stop=lua_toboolean(L,-1)!=0;
    lua_pop(L,1);
    return stop;
}
LuaObject Axis(lua_State* L,EMauiScrollAxis axis) {
    auto ref=gpg::REF_Make(&axis);                                            // 0x9897f0
    const auto name=ref.mType->GetLexical(ref);
    lua_pushstring(L,name.c_str());
    LuaObject value(L,-1);
    lua_pop(L,1);
    return value;
}
void Scroll(CScriptObject& object,const char* method,EMauiScrollAxis axis,float delta) {
    auto* L=object.Table().State();
    lua_pushnumber(L,delta);
    LuaObject value(L,-1);
    lua_pop(L,1);
    std::vector<LuaObject> unused;
    object.Call(method,unused,Axis(L,axis),value);                             // 0x989070, 0x989ab0
}

void LogFocus(CMauiControl* c,const char* message) {
    gpg::LOG_Printf(message,c->mName.c_str(),unsigned(reinterpret_cast<std::uintptr_t>(c)));
}
} // namespace

void MAUI_SetKeyboardFocus(CMauiControl* target,bool block) {
    ScopedWeakPtr<CScriptObject> previous(keyboard);
    keyboard.Set(target);
    blocksKeyDown=block;
    if (auto* old=static_cast<CMauiControl*>(previous.Get())) old->OnKeyboardFocusChange();
}
void MAUI_SetSceneKeyboardFocus(MauiSceneTarget* target,bool block) {
    auto* previous=sceneKeyboard;
    sceneKeyboard=target;
    blocksKeyDown=block;
    if (previous && previous->onKeyboardFocusChange) previous->onKeyboardFocusChange();
}
MauiSceneTarget* MAUI_SceneKeyboardFocus() { return sceneKeyboard; }
void MAUI_SetJoystickFocus(CMauiControl* target) { joystick.Set(target); }
CMauiControl* MAUI_KeyboardFocus() { return static_cast<CMauiControl*>(keyboard.Get()); }
CMauiControl* MAUI_JoystickFocus() { return static_cast<CMauiControl*>(joystick.Get()); }
bool MAUI_BlocksKeyDown() { return blocksKeyDown; }

void CMauiControl::RegisterReflection() {
    CScriptObject::RegisterReflection();
    static constexpr gpg::REnumValue axes[]={{MSA_Vert,"MSA_Vert"},{MSA_Horz,"MSA_Horz"}};
    static detail::SerializedEnumInfo axesType(typeid(EMauiScrollAxis),"EMauiScrollAxis",
        ".?AW4EMauiScrollAxis@Moho@@","MSA_",axes,std::size(axes));
    static CMauiControlTypeInfo info;
}
gpg::RType* CMauiControl::GetClass() const { return gpg::RTYPE_Of<CMauiControl>(); }
gpg::RRef CMauiControl::GetDerivedObjectRef() { return {this,GetClass()}; }

CMauiControl::CMauiControl(const LuaObject& table,CMauiControl* parent,std::string name)
    : mParent(parent),mLeft(table.State()),mRight(table.State()),mTop(table.State()),
      mBottom(table.State()),mWidth(table.State()),mHeight(table.State()),mDepth(table.State()),
      mName(std::move(name)) {
    RegisterReflection();
    if (!Attach(table)) throw LuaRuntimeError("Control requires a script table");
    if (parent) {
        parent->mChildren.push_back(this);
        SetHidden(parent->IsHidden());
        mRenderPass=parent->mRenderPass;
        mRootFrame=parent->mRootFrame;
    }
    LayoutVariable(table,"Left",mLeft);
    LayoutVariable(table,"Right",mRight);
    LayoutVariable(table,"Top",mTop);
    LayoutVariable(table,"Bottom",mBottom);
    LayoutVariable(table,"Width",mWidth);
    LayoutVariable(table,"Height",mHeight);
    LayoutVariable(table,"Depth",mDepth);
    mCachedDepth=mDepth.Get();
}
CMauiControl::~CMauiControl() {
    AbandonJoystickFocus();
    SetParent(nullptr);
    // The Lua owner releases allocated controls. Detach borrowed controls
    // too, since a host can supply a root on its own stack.
    while (!mChildren.empty()) mChildren.back()->SetParent(nullptr);
}

std::uint32_t CMauiControl::TextColor(std::uint32_t rgb) const {
    return (rgb&0x00ffffffu)|(AlphaMask(static_cast<long double>(mAlpha)*mFadeAlpha)&0xff000000u);
}
void CMauiControl::SetAlpha(float alpha) {
    mAlpha=alpha;
    mColor=AlphaMask(alpha);
}
void CMauiControl::SetFadeAlpha(float alpha) {
    mFadeAlpha=alpha;
    mColor=AlphaMask(static_cast<long double>(mAlpha)*alpha);
}

void CMauiControl::Invalidate() {
    for (auto* p=this;p;p=p->mParent) p->mDirty=true;
}
void CMauiControl::SetParent(CMauiControl* parent) {
    if (parent==mParent) return;
    for (auto* p=parent;p;p=p->mParent)
        if (p==this) throw LuaRuntimeError("Cyclic control parent");
    Invalidate();
    if (parent) parent->mChildren.push_back(this);
    if (mParent) {
        auto& list=mParent->mChildren;
        const auto slot=std::find(list.begin(),list.end(),this);
        if (slot!=list.end()) list.erase(slot);
    }
    mParent=parent;
    if (parent) parent->Invalidate();
}

void CMauiControl::OnInit() { Notify(*this,"OnInit"); }
CMauiControl* CMauiControl::Next(const CMauiControl* root) const {
    if (!mChildren.empty()) return mChildren.front();
    for (auto* p=this;p!=root && p->mParent;p=p->mParent) {
        const auto& list=p->mParent->mChildren;
        auto i=std::find(list.begin(),list.end(),p);
        if (i!=list.end() && ++i!=list.end()) return *i;
    }
    return nullptr;
}
void CMauiControl::Destroy() {
    if (mDestroyed) return;
    mDirty=mDestroyed=true;
    SetParent(nullptr);
    MauiControlLua::QueueDestroyed(*this);
    Notify(*this,"OnDestroy");
    ClearChildren();
}
void CMauiControl::ClearChildren() {
    // Teardown runs in reverse insertion order. Each control is unlinked
    // before entering its virtual destroy method.
    while (!mChildren.empty()) {
        auto* child=mChildren.back();
        mChildren.pop_back();
        child->Destroy();
    }
}
void CMauiControl::SetHidden(bool hidden) {
    if (OnHide(*this,hidden)) return;
    mHidden=hidden;
    for (std::size_t i=0;i<mChildren.size();) {
        auto* child=mChildren[i];
        child->SetHidden(hidden);
        if (i<mChildren.size() && mChildren[i]==child) ++i;
    }
}
void CMauiControl::SetHitTestDisabled(bool disabled,bool recursive) {
    mHitTestDisabled=disabled;
    if (recursive) for (auto* child:mChildren) child->SetHitTestDisabled(disabled,true);
}
bool CMauiControl::HitTest(float x,float y) {
    return mLeft.Get()<=x && x<mRight.Get() && mTop.Get()<=y && y<mBottom.Get();
}
CMauiControl* CMauiControl::Pick(float x,float y) {
    CMauiControl* best=nullptr;
    float depth=-std::numeric_limits<float>::infinity();                      // 0x1085ee0, 0x1085ec0
    for (auto* c=this;c;c=c->Next(this)) {
        if (!c->IsHidden() && !c->IsHitTestDisabled() && c->HitTest(x,y) &&
            c->mCachedDepth>depth) {
            best=c;
            depth=c->mCachedDepth;
        }
    }
    return best;
}
void CMauiControl::Dispatch(const MauiEvent& event) {
    auto* parent=mParent;
    if (!HandleEvent(event) && parent) parent->Dispatch(event);
}
void CMauiControl::MigrateRepeater(CMauiControl& other) {
    if (mUsingRepeater && other.mUsingRepeater)
        Notify(*this,"HandleRepeaterMigration",other.Table());
}
bool CMauiControl::HandleEvent(const MauiEvent& event) {
    return HandleMauiEvent(*this,event,mUsingRepeater);
}
void CMauiControl::OnFrame(float delta) {
    auto* L=Table().State();
    lua_pushnumber(L,delta);
    LuaObject value(L,-1);
    lua_pop(L,1);
    Notify(*this,"OnFrame",value);
}
void CMauiControl::OnLoseKeyboardFocus() { Notify(*this,"OnLoseKeyboardFocus"); }
void CMauiControl::OnKeyboardFocusChange() { Notify(*this,"OnKeyboardFocusChange"); }
void CMauiControl::AcquireKeyboardFocus(bool block) { MAUI_SetKeyboardFocus(this,block); }
void CMauiControl::AbandonKeyboardFocus() {
    if (MAUI_KeyboardFocus()==this) MAUI_SetKeyboardFocus(nullptr,true);
}
void CMauiControl::AcquireJoystickFocus() {
    MAUI_SetJoystickFocus(this);
    LogFocus(this,"Acquire Joystick Focus [%s]:0x%08x");
}
void CMauiControl::AbandonJoystickFocus() {
    if (MAUI_JoystickFocus()!=this) return;
    LogFocus(this,mParent?"Release Joystick Focus [%s]:0x%08x":"Abandon Joystick Focus [%s]:0x%08x");
    MAUI_SetJoystickFocus(mParent);
}
void CMauiControl::OnLoseJoystickFocus() {
    LogFocus(this,"Loosing Joystick Focus [%s]:0x%08x");
    Notify(*this,"OnLoseJoystickFocus");
}

bool CMauiControl::IsScrollable(EMauiScrollAxis axis) {                         // 0x988e50, 0x989990
    auto* L=Table().State();
    std::vector<LuaObject> result;
    if (!Call("IsScrollable",result,Axis(L,axis)) || result.empty() || !result[0].Push()) return false;
    bool answer=lua_toboolean(L,-1)!=0;
    lua_pop(L,1);
    return answer;
}
MauiScrollValues CMauiControl::GetScrollValues(EMauiScrollAxis axis) {
    auto* L=Table().State();
    MauiScrollValues values{};
    std::vector<LuaObject> result;
    if (Call("GetScrollValues",result,Axis(L,axis)) && result.size()==values.size()) {
        for (std::size_t i=0;i<values.size();++i) {
            if (!result[i].Push()) continue;
            values[i]=float(lua_tonumber(L,-1));
            lua_pop(L,1);
        }
    }
    return values;
}
void CMauiControl::ScrollLines(EMauiScrollAxis axis,float value) {
    Scroll(*this,"ScrollLines",axis,value);
}
void CMauiControl::ScrollPages(EMauiScrollAxis axis,float value) {
    // Both scroll entry points call the same Lua method.
    Scroll(*this,"ScrollLines",axis,value);
}
void CMauiControl::ScrollSetTop(EMauiScrollAxis axis,float value) {
    Scroll(*this,"ScrollSetTop",axis,value);
}

void CMauiControl::Dump() {
    gpg::LOG_Printf("--");
    gpg::LOG_Printf("CMauiControl name = %s, parent = %s",mName.c_str(),
                    mParent?mParent->mName.c_str():"no parent");
    gpg::LOG_Printf("Disabled hit test = %s Hidden = %s Frame Update = %s Render Pass = %d Alpha = %.3f",
                    mHitTestDisabled?"true":"false",mHidden?"true":"false",
                    mNeedsFrameUpdate?"true":"false",int(mRenderPass),mAlpha);
    if (mHidden) return;
    const float depth=mDepth.Get(),height=mHeight.Get(),width=mWidth.Get();
    const float bottom=mBottom.Get(),top=mTop.Get(),right=mRight.Get(),left=mLeft.Get();
    gpg::LOG_Printf("Left = %f Right = %.3f Top = %.3f Bottom = %.3f Width = %.3f Height = %.3f Depth = %.3f",
                    left,right,top,bottom,width,height,depth);
}
} // namespace Moho
