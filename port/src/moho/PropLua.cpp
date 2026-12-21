#include "PropLua.h"
#include "AniLuaInternal.h"
#include "EntityClass.h"
#include "Prop.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
int AddBoundedProp(lua_State* L) {                                           // 0x80a850
    auto* prop=ani_lua::Require<Prop>(L);                                     // 0x80abb0
    prop->AddBoundedProp(LuaArgument(L,2).ToNumber());
    return 0;
}

int GetMassValue(lua_State* L) {                                             // 0x80aa00
    auto* prop=ani_lua::Require<Prop>(L);
    lua_pushnumber(L,gpg::LoadX87(prop->mReclaimMass));
    return 1;
}

const LuaBinding methods[]={
    {"AddBoundedProp","Prop:AddBoundedProp(priority)",ani_lua::Invoke<AddBoundedProp>},
    {"GetMassValue","Prop:GetMassValue",ani_lua::Invoke<GetMassValue>},
};
} // namespace

PropLuaBindings::PropLuaBindings(LuaInitGroups& groups) {
    Prop::RegisterReflection();
    for (auto& method:methods)
        mForms.emplace_back(std::make_unique<CScrLuaBinder>(groups.sim,method,"Prop",&PropMethods()));
}
} // namespace Moho
