#include "MauiMesh.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "LuaVectors.h"

namespace Moho {
namespace {
int InternalCreateMesh(lua_State* L) {                                        // 0x9a8d50
    auto* parent=RequireScriptObject<CMauiControl>(L,2);
    auto* host=static_cast<MauiMeshHost*>(LuaBindingContext(L));
    auto& c=MauiControlLua::Get(L).Create<CMauiMesh>(LuaObject(L,1),parent,host);
    c.OnInit();
    c.Table().PushArgument(L);
    return 1;
}
int SetMesh(lua_State* L) {                                                   // 0x9a8f60
    ani_lua::Require<CMauiMesh>(L)->SetMesh(LuaArgument(L,2).ToString());
    lua_settop(L,1);
    return 1;
}
int SetOrientation(lua_State* L) {                                            // 0x9a90e0
    auto* c=ani_lua::Require<CMauiMesh>(L);
    c->SetOrientation(SCR_ReadRotation(LuaObject(L,2)));
    lua_settop(L,1);
    return 1;
}
using ani_lua::Invoke;
const LuaBinding methods[]{
    {"InternalCreateMesh","InternalCreateMesh(luaobj,parent) -- for internal use by CreateMesh()",Invoke<InternalCreateMesh>},
    {"SetMesh","SetMesh(meshBPName)",Invoke<SetMesh>},
    {"SetOrientation","SetOrientation(quaternion)",Invoke<SetOrientation>}
};
} // namespace

void MAUI_RegisterMeshMethods(lua_State* L,MauiMeshHost* host) {
    CMauiMesh::RegisterReflection();
    static LuaMetatableFactory factory;
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.mesh_methods",factory,"CMauiMesh");
    CScrLuaBaseClassSpec parent(groups.user,factory,MauiControlLua::Factory(),
                                "CMauiMesh","derived from CMauiControl");
    CScrLuaBinder create(groups.user,methods[0],"<global>",nullptr,host);
    CScrLuaBinder mesh(groups.user,methods[1],"CMauiMesh",&factory);
    CScrLuaBinder orientation(groups.user,methods[2],"CMauiMesh",&factory);
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
} // namespace Moho
