#include "MauiFrame.h"
#include "MauiControlLua.h"
#include "AniLuaInternal.h"
#include "LuaBinder.h"
#include "LuaUtility.h"

namespace Moho {
namespace {
CMauiFrame& Frame(lua_State* L) { return *ani_lua::Require<CMauiFrame>(L); }
int InternalCreateFrame(lua_State* L) {
    auto& frame=MauiControlLua::Get(L).Create<CMauiFrame>(LuaObject(L,1));
    frame.OnInit();
    frame.Table().PushArgument(L);
    return 1;
}
int GetTopmostDepth(lua_State* L) { lua_pushnumber(L,Frame(L).GetTopmostDepth());return 1; }
int GetTargetHead(lua_State* L) { lua_pushnumber(L,float(Frame(L).GetTargetHead()));return 1; }
int SetTargetHead(lua_State* L) {
    Frame(L).SetTargetHead(LuaArgument(L,2).ToInteger());
    lua_settop(L,1);
    return 1;
}

using ani_lua::Invoke;
const LuaBinding create{"InternalCreateFrame","InternalCreateFrame(luaobj) -- For internal use by CreateFrame()",Invoke<InternalCreateFrame>};
const LuaBinding methods[]{
    {"GetTopmostDepth","float GetTopmostDepth()",Invoke<GetTopmostDepth>},
    {"GetTargetHead","int GetTargetHead()",Invoke<GetTargetHead>},
    {"SetTargetHead","SetTargetHead(int)",Invoke<SetTargetHead>},
};
} // namespace

void MAUI_RegisterFrameMethods(lua_State* L) {
    CMauiFrame::RegisterReflection();
    static LuaMetatableFactory factory;
    LuaInitGroups groups;
    CScrLuaClassBinder table(groups.user,"moho.frame_methods",factory,"CMauiFrame");
    CScrLuaBaseClassSpec base(groups.user,factory,MauiControlLua::Factory(),
                              "CMauiFrame","derived from CMauiControl");
    CScrLuaBinder global(groups.user,create);
    std::vector<std::unique_ptr<CScrLuaBinder>> bindings;
    for (const auto& fn:methods)
        bindings.emplace_back(std::make_unique<CScrLuaBinder>(groups.user,fn,"CMauiFrame",&factory));
    const int top=lua_gettop(L);
    groups.user.Apply(L);
    lua_settop(L,top);
}
std::shared_ptr<CMauiFrame> MAUI_CreateFrame(lua_State* L) {
    struct Stack {
        lua_State* L;
        int top;
        ~Stack() { lua_settop(L,top); }
    } stack{L,lua_gettop(L)};
    auto module=LuaImport(L,"/lua/maui/frame.lua");
    if (!module.Push() || !lua_istable(L,-1)) return {};
    lua_getfield(L,-1,"Frame");
    if (lua_pcall(L,0,1,0)) return {};
    auto* frame=RequireScriptObject<CMauiFrame>(L,-1);
    auto owned=MauiControlLua::Get(L).Release(*frame);
    if (!owned) return frame->shared_from_this();
    return std::shared_ptr<CMauiFrame>(static_cast<CMauiFrame*>(owned.release()));
}
} // namespace Moho
