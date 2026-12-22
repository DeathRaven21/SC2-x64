#include "MauiCursorLua.h"
#include "UIManager.h"
#include <algorithm>
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include <cstdint>

namespace Moho {
namespace {
char key;
MauiCursorLua* Session(lua_State* L) {
    lua_pushlightuserdata(L,&key);
    lua_rawget(L,LUA_REGISTRYINDEX);
    auto* owner=static_cast<MauiCursorLua*>(lua_touserdata(L,-1));
    lua_pop(L,1);
    return owner;
}
MauiCursorLua& Active(lua_State* L) {
    if (auto* session=Session(L)) return *session;
    throw LuaRuntimeError("Cursor owner is no longer active");
}

int CreateCursor(lua_State* L) {                                              // 0x98bd70
    // Only an explicit nil selects the textured device default. An omitted
    // slot is converted as an absent Boolean argument.
    const bool device=lua_isnil(L,3) || LuaArgument(L,3).ToBoolean();
    auto& cursor=Active(L).Create(LuaObject(L,1),device);
    cursor.Table().PushArgument(L);
    return 1;
}
int Set(lua_State* L) {                                                       // 0xa4da00
    Active(L).Set(lua_isnoneornil(L,1)?nullptr:ani_lua::Require<CMauiCursor>(L));
    return 0;
}
int Get(lua_State* L) {                                                       // 0xa4dc30
    auto* session=Session(L);
    if (auto* cursor=session?session->Current():nullptr) cursor->Table().PushArgument(L);
    else lua_pushnil(L);
    return 1;
}

int NewTexture(lua_State* L) {                                                // 0x98bf20
    const char* name=LuaArgument(L,2).ToString();
    if (!name) throw LuaRuntimeError("Cursor requires a texture path");
    auto& cursor=*ani_lua::Require<CMauiCursor>(L);
    cursor.SetNewTexture(name);
    cursor.SetHotspot(LuaArgument(L,3).ToInteger(),LuaArgument(L,4).ToInteger());
    return 0;
}
int DefaultTexture(lua_State* L) {                                            // 0x98c690
    auto& cursor=*ani_lua::Require<CMauiCursor>(L);
    cursor.SetDefaultTexture(LuaArgument(L,2).ToString());
    const int x=LuaArgument(L,3).ToInteger(),y=LuaArgument(L,4).ToInteger();
    cursor.SetDefaultHotspot(x,y);
    cursor.SetHotspot(x,y);
    return 0;
}
int SetColor(lua_State* L) {                                                  // 0x98c130
    const float n=LuaArgument(L,2).ToNumber();
    auto value=n>=-0x1p63f && n<0x1p63f?std::uint32_t(std::int64_t(n)):0u;
    ani_lua::Require<CMauiCursor>(L)->SetColor(value);
    return 0;
}
int UseQuad(lua_State* L) {                                                   // 0x98c520
    ani_lua::Require<CMauiCursor>(L)->UseQuadCursor(LuaArgument(L,2).ToBoolean());
    return 0;
}
int Reset(lua_State* L) {                                                     // 0x98c8c0
    ani_lua::Require<CMauiCursor>(L)->ResetToDefault();
    return 0;
}
int Joystick(lua_State* L) {                                                  // 0x98c9f0
    lua_pushboolean(L,ani_lua::Require<CMauiCursor>(L)->IsJoystickCursor());
    return 1;
}
template<bool value> int Device(lua_State* L) {                               // 0x98c2a0, 0x98c3e0
    ani_lua::Require<CMauiCursor>(L)->SetDeviceVisible(value);
    return 0;
}
template<bool value> int Pad(lua_State* L) {                                  // 0x98cb40, 0x98cc60
    ani_lua::Require<CMauiCursor>(L)->SetJoystickVisible(value);
    return 0;
}
template<bool value> int Visible(lua_State* L) {                              // 0x98cd90, 0x98ceb0
    auto& cursor=*ani_lua::Require<CMauiCursor>(L);
    if (value) cursor.Show();
    else cursor.Hide();
    return 0;
}
template<bool value> int Global(lua_State* L) {                               // 0x98cf70, 0x98d010
    if (auto* cursor=Active(L).Current()) cursor->SetVisible(value);
    return 0;
}

using ani_lua::Invoke;
const LuaBinding globals[]{
    {"_c_CreateCursor","_c_CreateCursor(luaobj,spec)",Invoke<CreateCursor>},
    {"UI_ShowCursor","Global ShowCursor",Invoke<Global<true>>},
    {"UI_HideCursor","Global Hide Cursor",Invoke<Global<false>>},
    {"SetCursor","SetCursor(cursor)",Invoke<Set>},
    {"GetCursor","GetCursor()",Invoke<Get>},
};
const LuaBinding methods[]{
    {"SetNewTexture","Cursor:SetTexture(filename, hotspotX, hotspotY, color)",Invoke<NewTexture>},
    {"SetColor","Cursor:SetColor(color)",Invoke<SetColor>},
    {"ShowDeviceCursor","Cursor:ShowDeviceCursor()",Invoke<Device<true>>},
    {"HideDeviceCursor","Cursor:HideDeviceCursor()",Invoke<Device<false>>},
    {"UseQuadCursor","Cursor:UseQuadCursor( bool )",Invoke<UseQuad>},
    {"SetDefaultTexture","Cursor:SetDefaultTexture(filename, hotspotX, hotspotY)",Invoke<DefaultTexture>},
    {"ResetToDefault","Cursor:ResetToDefault()",Invoke<Reset>},
    {"IsJoystickCursor","Cursor:IsJoystickCursor()",Invoke<Joystick>},
    {"HideJoystickCursor","Cursor:HideJoystickCursor()",Invoke<Pad<false>>},
    {"ShowJoystickCursor","Cursor:ShowJoystickCursor()",Invoke<Pad<true>>},
    {"Hide","Cursor:Show()",Invoke<Visible<false>>},
    {"Show","Cursor:Show()",Invoke<Visible<true>>},
};
} // namespace

MauiCursorLua::MauiCursorLua(lua_State* L,MauiCursorHost& host) : mState(L),mHost(host) {
    if (Session(L)) throw LuaRuntimeError("Cursor owner is already active");
    CMauiCursor::RegisterReflection();
    static LuaMetatableFactory factory;                                       // 0x1577e24
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.cursor_methods",factory,"CMauiCursor");
    std::vector<std::unique_ptr<CScrLuaBinder>> forms;
    for (auto& fn:globals) forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn));
    for (auto& fn:methods)
        forms.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CMauiCursor",&factory));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
    lua_pushlightuserdata(L,&key);
    lua_pushlightuserdata(L,this);
    lua_rawset(L,LUA_REGISTRYINDEX);
}
MauiCursorLua::~MauiCursorLua() {
    lua_pushlightuserdata(mState,&key);
    lua_pushnil(mState);
    lua_rawset(mState,LUA_REGISTRYINDEX);
}

CMauiCursor* MauiCursorLua::Current() const {
    auto* manager=CUIManager::Current();
    if (manager && manager->State()==mState) return manager->Cursor();
    return mCurrent;
}
void MauiCursorLua::Set(CMauiCursor* cursor) {
    if (auto* manager=CUIManager::Current();manager && manager->State()==mState)
        manager->SetCursor(cursor);
    mCurrent=cursor;
}
void MauiCursorLua::Release(lua_State* L,CMauiCursor* cursor) {
    auto* owner=L?Session(L):nullptr;
    if (!owner || !cursor) return;
    if (owner->mCurrent==cursor) owner->mCurrent=nullptr;
    auto& entries=owner->mObjects;
    auto it=std::find_if(entries.begin(),entries.end(),[&](auto& p){return p.get()==cursor;});
    if (it!=entries.end()) entries.erase(it);
}

CMauiCursor& MauiCursorLua::Create(const LuaObject& table,bool deviceTexture) {
    mObjects.emplace_back(std::make_unique<CMauiCursor>(mHost,table,deviceTexture));
    return *mObjects.back();
}
} // namespace Moho
