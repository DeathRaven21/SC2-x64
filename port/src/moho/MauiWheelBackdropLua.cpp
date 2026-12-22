#include "MauiWheelBackdropLua.h"
#include "MauiWheelBackdrop.h"
#include "MauiBitmapLua.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
CMauiWheelBackdrop& Backdrop(lua_State* L) { return *ani_lua::Require<CMauiWheelBackdrop>(L); }
int Self(lua_State* L) { lua_settop(L,1);return 1; }

int InternalCreateWheelBackdrop(lua_State* L) {                               // 0x9b0950
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& wheel=MauiControlLua::Get(L).Create<CMauiWheelBackdrop>(LuaObject(L,1),parent);
    wheel.OnInit();
    return Self(L);
}
int SetInnerThickness(lua_State* L) {                                        // 0x9b0b60
    auto& c=Backdrop(L);
    c.mInnerThickness=LuaArgument(L,2).ToNumber();
    c.SetName(gpg::STR_Printf("WheelBackdrop InnerThickness=%f",c.mInnerThickness));
    return Self(L);
}
int SetOuterThickness(lua_State* L) {                                        // 0x9b0d50
    auto& c=Backdrop(L);
    c.mOuterThickness=LuaArgument(L,2).ToNumber();
    c.SetName(gpg::STR_Printf("WheelBackdrop OuterThickness=%f",c.mOuterThickness));
    return Self(L);
}
int SetNumberOfSegments(lua_State* L) {                                      // 0x9b0f40
    auto& c=Backdrop(L);
    float n=LuaArgument(L,2).ToNumber();
    c.mSegments=n>=-0x1p63f && n<0x1p63f ? unsigned(std::int64_t(n)):0;
    c.SetName(gpg::STR_Printf("WheelBackdrop NumberOfSegments=%d",int(c.mSegments)));
    return Self(L);
}
int GetNumberOfSegments(lua_State* L) {                                      // 0x9b1160
    lua_pushnumber(L,float(int(Backdrop(L).mSegments)));
    return 1;
}
int SetHoldTimeout(lua_State* L) {                                           // 0x9b12b0
    Backdrop(L).mHoldTimeout=LuaArgument(L,2).ToNumber();
    return Self(L);
}

using ani_lua::Invoke;
const LuaBinding create{"InternalCreateWheelBackdrop",
    "InternalCreateWheelBackdrop(luaobj,parent) -- for internal use by CreateWheelBackdrop()",Invoke<InternalCreateWheelBackdrop>};
const LuaBinding methods[]{
    {"SetInnerThickness","WheelBackdrop:SetInnerThickness(float)",Invoke<SetInnerThickness>},
    {"SetOuterThickness","WheelBackdrop:SetOuterThickness(float)",Invoke<SetOuterThickness>},
    {"SetNumberOfSegments","WheelBackdrop:SetNumberOfSegments(uint32)",Invoke<SetNumberOfSegments>},
    {"GetNumberOfSegments","int WheelBackdrop:GetNumberOfSegments()",Invoke<GetNumberOfSegments>},
    {"SetHoldTimeout","int WheelBackdrop:SetHoldTimeout(float seconds)",Invoke<SetHoldTimeout>},
};
} // namespace

void MAUI_RegisterWheelBackdropMethods(lua_State* L) {
    CMauiWheelBackdrop::RegisterReflection();
    static LuaMetatableFactory factory;                                        // 0x1577e94
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.wheelbackdrop_methods",factory,"CMauiWheelBackdrop");
    CScrLuaBaseClassSpec base(groups.user,factory,MAUI_BitmapFactory(),
                              "CMauiWheelBackdrop","derived from CMauiBitmap");
    CScrLuaBinder global(groups.user,create);
    std::vector<std::unique_ptr<CScrLuaBinder>> bindings;
    for (const auto& fn:methods)
        bindings.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CMauiWheelBackdrop",&factory));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
