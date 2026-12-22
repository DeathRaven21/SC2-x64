#include "MauiWheelBitsLua.h"
#include "MauiWheelBits.h"
#include "MauiBitmapLua.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "D3DDevice.h"
#include "ScriptColor.h"

namespace Moho {
namespace {
CMauiWheelBits& Bits(lua_State* L) { return *ani_lua::Require<CMauiWheelBits>(L); }
int Self(lua_State* L) { lua_settop(L,1);return 1; }

int InternalCreateWheelBits(lua_State* L) {                               // 0x9b22a0
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& wheel=MauiControlLua::Get(L).Create<CMauiWheelBits>(LuaObject(L,1),parent);
    wheel.OnInit();
    return Self(L);
}
int AddLayer(lua_State* L) {                                                  // 0x9b24b0
    auto& c=Bits(L);
    c.AddLayer(LuaArgument(L,2).ToInteger(),LuaArgument(L,3).ToNumber(),
               LuaArgument(L,4).ToNumber(),LuaArgument(L,5).ToNumber(),
               LuaArgument(L,6).ToNumber(),LuaArgument(L,7).ToNumber());
    return Self(L);
}
int AddColorLayer(lua_State* L) {                                             // 0x9b2760
    auto& c=Bits(L);
    c.AddColorLayer(LuaArgument(L,2).ToInteger(),LuaArgument(L,3).ToNumber(),
                    LuaArgument(L,4).ToNumber(),LuaArgument(L,5).ToNumber(),
                    LuaArgument(L,6).ToNumber());
    return Self(L);
}
int SetLayerRotation(lua_State* L) {                                          // 0x9b29d0
    auto& c=Bits(L);
    const float rotation=LuaArgument(L,3).ToNumber()*.01745329238474369f;
    const double index=double(LuaArgument(L,2).ToNumber())-1.;
    if (index>=-0x1p63 && index<0x1p63) {
        auto id=std::uint32_t(std::int64_t(index));
        if (id<c.mLayers.size()) c.mLayers[id].rotation=rotation;
    }
    return Self(L);
}
int SetColor(lua_State* L) {                                                  // 0x9b2bd0
    auto& c=Bits(L);
    std::uint32_t color=0;
    if (lua_type(L,2)!=LUA_TSTRING || !SCR_ParseColor(lua_tostring(L,2),color)) color=0;
    c.mLayerColor=color;
    return Self(L);
}
int SetTextureSheet(lua_State* L) {                                           // 0x9b2dc0
    auto& c=Bits(L);
    auto* path=LuaArgument(L,2).ToString();
    auto* resources=static_cast<ID3DDeviceResources*>(LuaBindingContext(L));
    if (!resources) resources=CD3DDevice::Get().GetResources();
    if (!resources || !path) throw LuaRuntimeError("Missing wheel texture");
    c.SetTextureSheet(*resources,path);
    return Self(L);
}

using ani_lua::Invoke;
const LuaBinding create{"InternalCreateWheelBits",
    "InternalCreateWheelBits(luaobj,parent) -- for internal use by CreateWheelBits()",Invoke<InternalCreateWheelBits>};
const LuaBinding methods[]{
    {"AddLayer","AddLayer(layernum, u0, v0, u1, v1, alpha)",Invoke<AddLayer>},
    {"AddColorLayer","AddColorLayer(layernum, u0, v0, u1, v1)",Invoke<AddColorLayer>},
    {"SetLayerRotation","SetLayerRotation( id, rotation )",Invoke<SetLayerRotation>},
    {"SetColor","WheelBits:SetColor(color)",Invoke<SetColor>},
    {"SetTextureSheet","WheelBits:SetTextureSheet( textureName )",Invoke<SetTextureSheet>},
};
} // namespace

void MAUI_RegisterWheelBitsMethods(lua_State* L,ID3DDeviceResources* resources) {
    CMauiWheelBits::RegisterReflection();
    static LuaMetatableFactory factory;                                        // 0x1577e9c
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.wheelbits_methods",factory,"CMauiWheelBits");
    CScrLuaBaseClassSpec base(groups.user,factory,MAUI_BitmapFactory(),
                              "CMauiWheelBits","derived from CMauiBitmap");
    CScrLuaBinder global(groups.user,create);
    std::vector<std::unique_ptr<CScrLuaBinder>> bindings;
    for (const auto& fn:methods)
        bindings.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CMauiWheelBits",&factory,resources));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
