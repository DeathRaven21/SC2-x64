#include "MauiWheelSelectorLua.h"
#include "MauiWheelSelector.h"
#include "MauiBitmapLua.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "gpg/Str.h"
#include "BatchCache.h"
#include <climits>

namespace Moho {
namespace {
CMauiWheelSelector& Selector(lua_State* L) { return *ani_lua::Require<CMauiWheelSelector>(L); }
int Self(lua_State* L) { lua_settop(L,1);return 1; }

int InternalCreateWheelSelector(lua_State* L) {                               // 0x9b53b0
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto& wheel=MauiControlLua::Get(L).Create<CMauiWheelSelector>(LuaObject(L,1),parent);
    wheel.OnInit();
    return Self(L);
}
unsigned Number(lua_State* L,int arg) {
    const float n=LuaArgument(L,arg).ToNumber();
    return n>=-0x1p63f && n<0x1p63f ? unsigned(std::int64_t(n)):0;
}
int SelectAnalogControl(lua_State* L) {                                       // 0x9b55c0
    auto& c=Selector(L);
    auto id=Number(L,2);
    if (id==1 || id==2) c.mAnalogControl=id;
    c.SetName(gpg::STR_Printf("WheelSelector SelectAnalogControl=%d",int(id)));
    return Self(L);
}
int SetRadius(lua_State* L) {                                                 // 0x9b57f0
    Selector(L).mRadius=LuaArgument(L,2).ToNumber();
    return Self(L);
}
int SetNumberOfSelections(lua_State* L) {                                     // 0x9b5980
    auto& c=Selector(L);
    c.mSelection=0;
    c.mSelections=Number(L,2);
    c.SetName(gpg::STR_Printf("WheelSelector NumberOfSelections=%d",int(c.mSelections)));
    return Self(L);
}
int GetNumberOfSelections(lua_State* L) {                                     // 0x9b5bb0
    lua_pushnumber(L,float(int(Selector(L).mSelections)));
    return 1;
}
int GetCurrentSelectionIndex(lua_State* L) {                                  // 0x9b5d00
    auto& c=Selector(L);
    lua_pushnumber(L,c.mSelected?float(int(c.mSelection)):0.f);
    return 1;
}
int GetSelectionAngle(lua_State* L) {                                          // 0x9b5e50
    lua_pushnumber(L,Selector(L).mAngle*57.295780181884765625f);
    return 1;
}
int GetDefaultOffsetAngle(lua_State* L) {                                      // 0x9b5fa0
    lua_pushnumber(L,Selector(L).mOffset*57.295780181884765625f);
    return 1;
}
int SetDefaultOffsetAngle(lua_State* L) {                                      // 0x9b60f0
    Selector(L).mOffset=LuaArgument(L,2).ToNumber()*.01745329238474369f;
    return Self(L);
}
int RethinkSelection(lua_State* L) {                                          // 0x9b6290
    Selector(L).RethinkSelection();
    return Self(L);
}
int GetIconPosition(lua_State* L) {                                           // 0x9b63e0
    const auto p=Selector(L).IconPosition(Number(L,2),Number(L,3));
    for (auto v:{p.x,p.y}) lua_pushnumber(L,float(v>=-0x1p31f && v<0x1p31f ? int(v):INT_MIN));
    return 2;
}
int SetUnderlayTexture(lua_State* L) {                                        // 0x9b6610
    auto& c=Selector(L);
    const unsigned border=lua_gettop(L)<3?1:Number(L,3);
    if (lua_isstring(L,2)) {
        auto& cache=*static_cast<BatchTextureCache*>(LuaBindingContext(L));
        if (auto texture=cache.File(lua_tostring(L,2),border)) c.SetUnderlayTexture(texture);
        else c.SetUnderlayTexture(cache.Solid(0xffaaaa00u));
    }
    return Self(L);
}

using ani_lua::Invoke;
const LuaBinding create{"InternalCreateWheelSelector",
    "InternalCreateWheelSelector(luaobj,parent) -- for internal use by CreateWheelSelector()",Invoke<InternalCreateWheelSelector>};
const LuaBinding methods[]{
    {"SelectAnalogControl","WheelSelector:SelectAnalogControl( uint32 )",Invoke<SelectAnalogControl>},
    {"SetRadius","SetRadius( float )",Invoke<SetRadius>},
    {"SetNumberOfSelections","WheelSelector:SetNumberOfSelections(uint32)",Invoke<SetNumberOfSelections>},
    {"GetNumberOfSelections","int WheelSelector:GetNumberOfSelections()",Invoke<GetNumberOfSelections>},
    {"GetCurrentSelectionIndex","int WheelSelector:GetCurrentSelectionIndex()",Invoke<GetCurrentSelectionIndex>},
    {"GetSelectionAngle","float GetSelectionAngle().  Returns angle in degrees.",Invoke<GetSelectionAngle>},
    {"GetDefaultOffsetAngle","float GetDefaultOffsetAngle().  Returns angle in degrees.",Invoke<GetDefaultOffsetAngle>},
    {"SetDefaultOffsetAngle","SetDefaultOffsetAngle( float ).  Input angle in degrees.",Invoke<SetDefaultOffsetAngle>},
    {"RethinkSelection","int WheelSelector:RethinkSelection()",Invoke<RethinkSelection>},
    {"GetIconPosition","int,int GetIconPosition(wheelSelector, int index, int max)",Invoke<GetIconPosition>},
    {"SetUnderlayTexture","SetUnderlayTexture( texture )",Invoke<SetUnderlayTexture>},
};
} // namespace

void MAUI_RegisterWheelSelectorMethods(lua_State* L,BatchTextureCache* cache) {
    if (!cache) cache=&BatchTextureCache::Get();
    CMauiWheelSelector::RegisterReflection();
    static LuaMetatableFactory factory;                                        // 0x1577ea4
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.wheelselector_methods",factory,"CMauiWheelSelector");
    CScrLuaBaseClassSpec base(groups.user,factory,MAUI_BitmapFactory(),
                              "CMauiWheelSelector","derived from CMauiBitmap");
    CScrLuaBinder global(groups.user,create);
    std::vector<std::unique_ptr<CScrLuaBinder>> bindings;
    for (const auto& fn:methods)
        bindings.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CMauiWheelSelector",&factory,cache));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
