#include "UIEconomyLua.h"
#include "UserFrame.h"
#include "../gpg/FloatMath.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
UIEconomyLua& Host(lua_State* L) { return *static_cast<UIEconomyLua*>(LuaBindingContext(L)); }
int Totals(lua_State* L) { return Host(L).GetEconomyTotals(L); }
int Sharing(lua_State* L) { return Host(L).GetResourceSharing(L); }
int Ticks(lua_State* L) {                                                       // 0xa3f010
    lua_pushnumber(L,10.f);
    return 1;
}
} // namespace

int UIEconomyLua::GetEconomyTotals(lua_State* L) const {
    if (!mView.frames) return 0;
    auto* army=mView.frames->Player().Army(mView.army);
    const auto totals=army?army->mVariable.mEconomy:SEconTotals{};
    ECON_RegisterReflection();
    constexpr const char* fields[]={"stored","income","reclaimed","lastUseRequested","lastUseActual","maxStorage"};
    int first=lua_gettop(L)+1;
    for (int i=0;i<6;++i) lua_createtable(L,3,0);
    for (int i=0;i<3;++i) {
        auto resource=EEconResource(i);
        auto ref=gpg::REF_Make(&resource);
        auto key=ref.mType->GetLexical(ref);
        for (int row=0;row<5;++row) {
            lua_pushnumber(L,gpg::LoadX87(totals.mValues[row][i]));
            lua_setfield(L,first+row,key.c_str());
        }
        // The original passes only the low dword of each uint64 through
        // the signed integer setter (CVTSI2SS at 0x4f5ac7).
        lua_pushnumber(L,float(int(unsigned(totals.mTotals[i]))));
        lua_setfield(L,first+5,key.c_str());
    }
    lua_createtable(L,0,6);
    for (int row=0;row<6;++row) {
        lua_pushvalue(L,first+row);
        lua_setfield(L,-2,fields[row]);
    }
    lua_replace(L,first);
    lua_settop(L,first);
    return 1;
}
int UIEconomyLua::GetResourceSharing(lua_State* L) const {
    if (!mView.frames) return 0;
    auto* army=mView.frames->Player().Army(mView.army);
    lua_pushboolean(L,army && army->mVariable.mUnknown54);
    return 1;
}

const LuaBinding UIEconomyLua::bindings[3]={
    {"GetEconomyTotals","table GetEconomyTotals()",Totals},
    {"GetResourceSharing","bool GetResourceSharing()",Sharing},
    {"GetSimTicksPerSecond","int GetSimTicksPerSecond()",Ticks}
};

UIEconomyBindings::UIEconomyBindings(LuaInitGroups& groups,UIEconomyLua& host)
    : mTotals(groups.user,UIEconomyLua::bindings[0],"<global>",nullptr,&host),
      mSharing(groups.user,UIEconomyLua::bindings[1],"<global>",nullptr,&host),
      mTicks(groups.user,UIEconomyLua::bindings[2],"<global>",nullptr,&host) {}

void UIEconomyLua::Register(lua_State* L) { RegisterLuaBindings(L,bindings,3,this); }
} // namespace Moho
