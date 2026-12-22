#include "WorldCursorLua.h"
#include "StretchCursor.h"
#include "UserPanelQueries.h"
#include "LuaVectors.h"
#include "UserWorldInput.h"

namespace Moho {
namespace {
char key,reticleKey;
UIReticleManager* Reticle(lua_State* L) {
    lua_pushlightuserdata(L,&reticleKey);
    lua_rawget(L,LUA_REGISTRYINDEX);
    auto* result=static_cast<UIReticleManager*>(lua_touserdata(L,-1));
    lua_pop(L,1);
    return result;
}
WorldCursorLua* Session(lua_State* L) {
    lua_pushlightuserdata(L,&key);
    lua_rawget(L,LUA_REGISTRYINDEX);
    auto* result=static_cast<WorldCursorLua*>(lua_touserdata(L,-1));
    lua_pop(L,1);
    return result;
}
WorldCursorLua& Current(lua_State* L) {
    auto* instance=Session(L);
    if (!instance) throw LuaRuntimeError("Cursor view is no longer active");
    return *instance;
}
WorldCursorLua& View(lua_State* L) {
    auto& v=Current(L);
    if (CScriptObject::Find(L,1)!=&v.widget) throw LuaRuntimeError("Expected the active world view");
    return v;
}

int MouseWorldPosition(lua_State* L) {                                       // 0xa41f40
    SCR_VectorObject(L,Current(L).state.current.position).PushArgument(L);
    return 1;
}
int UseGamepad(lua_State* L) {                                                // 0xa4df60
    lua_pushboolean(L,Current(L).services.controller);
    return 1;
}
int CommandsFocus(lua_State* L) {                                             // 0xbcf1e0
    auto& v=Current(L);
    lua_pushboolean(L,v.hasFocusOwner && v.focusedControl==v.commandPanel);
    return 1;
}
int Stretch(lua_State* L) {                                                   // 0xc073a0
    auto* reticle=Reticle(L);
    auto* view=Session(L);
    if (!(reticle?reticle->HasEnemyTarget():view && view->stretchEnemy)) return 0;
    // The x86 callback returns one without pushing a value. With arguments
    // the last argument is returned. With none it returns the function
    // itself. Retrieve it explicitly instead of reading below the Lua base.
    if (!lua_gettop(L)) {
        lua_Debug frame{};
        if (!lua_getstack(L,0,&frame) || !lua_getinfo(L,"f",&frame)) return 0;
    }
    return 1;
}
int Pathable(lua_State* L) {                                                  // 0xc28a10
    lua_pushboolean(L,View(L).view.CanMove());
    return 1;
}
int Order(lua_State* L) {                                                     // 0xc29190
    auto& v=Current(L);
    auto& cursor=v.state.current;
    if (cursor.valid) {
        auto order=v.view.ContextEvent(cursor,0,v.services,false);
        if (order.kind==WorldOrderEvent::Command) {
            auto ref=gpg::REF_Make(&order.action);
            lua_pushstring(L,ref.mType->GetLexical(ref).c_str());
            return 1;
        }
    }
    lua_pushnil(L);
    return 1;
}
int Highlight(lua_State* L) {                                                 // 0xc29480
    lua_pushboolean(L,Current(L).state.current.hoveredCommand!=~0u);
    return 1;
}
int Convert(lua_State* L) {                                                   // 0xc29860
    lua_pushboolean(L,View(L).input.canConvert);
    return 1;
}
int CategoryContains(lua_State* L) {
    auto* orders=Current(L).orders;
    return orders?user_query::CategoryContains(L,orders->rules):0;
}

using ani_lua::Invoke;
const LuaBinding globals[]{
    {"GetMouseWorldPos","vector GetMouseWorldPos()",Invoke<MouseWorldPosition>},
    {"UseGamepad","UseGamepad() -- Returns if we want our UI to be gamepad-based.  Returns true always on X360",Invoke<UseGamepad>},
    {"UICommandsHasFocus","UICommandsHasFocus()",Invoke<CommandsFocus>},
    {"StretchCursorHasEnemyTarget","StretchCursorHasEnemyTarget() Returns true if an enemy is currently targeted by the stretch cursor",Invoke<Stretch>},
};
const LuaBinding contains{"EntityCategoryContains","See if a unit category contains this unit",Invoke<CategoryContains>};
void EnsureStretch(lua_State* L) {
    auto& entry=globals[3];
    lua_getglobal(L,entry.name);
    bool installed=lua_tocfunction(L,-1)==entry.callback;
    lua_pop(L,1);
    if (!installed) RegisterLuaBindings(L,&entry,1,nullptr);
}
const LuaBinding methods[]{
    {"UICheckSelectionPathableState","UICheckSelectionPathableState - returns true if the selected units can path to the cursor location",Invoke<Pathable>},
    {"GetRightMouseButtonOrder","string moho.UIWorldView:GetRightMouseButtonOrder()",Invoke<Order>},
    {"HasHighlightCommand","bool moho.UIWorldView:HasHighlightCommand()",Invoke<Highlight>},
    {"ShowConvertToPatrolCursor","bool moho.UIWorldView:ShowConvertToPatrolCursor()",Invoke<Convert>},
};

struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};
} // namespace

void UIReticleManager::Register(LuaInitGroups& groups) {
    binding=std::make_unique<CScrLuaBinder>(groups.user,globals[3]);
}

void UIReticleManager::Register(lua_State* L) {
    if (!L) return;
    if (auto* other=Reticle(L); other && other!=this)
        throw LuaRuntimeError("Only one stretch cursor can be active per user state");
    if (bound && bound!=L) Unbind();
    EnsureStretch(L);
    bound=L;
    lua_pushlightuserdata(L,&reticleKey);
    lua_pushlightuserdata(L,this);
    lua_rawset(L,LUA_REGISTRYINDEX);
}

void UIReticleManager::Unbind() {
    if (!bound) return;
    lua_pushlightuserdata(bound,&reticleKey);
    lua_pushnil(bound);
    lua_rawset(bound,LUA_REGISTRYINDEX);
    bound=nullptr;
}

WorldCursorLua::WorldCursorLua(CScriptObject& w,UserWorldInput& i,UserWorldView& v,
                               WorldOrderServices& s,WorldCursorState& hit,UserOrderContext* client)
    : widget(w),input(i),view(v),services(s),state(hit),orders(client) {
    auto* L=widget.Table().State();
    if (!L || Session(L)) throw LuaRuntimeError("Cursor requires one live viewport per user state");
    Stack stack{L};
    RegisterLuaVectors(L);
    RegisterLuaBindings(L,globals,3,nullptr);
    EnsureStretch(L);
    if (client && client->rules) {
        lua_getglobal(L,"EntityCategoryContains");
        bool bound=lua_isfunction(L,-1);
        lua_pop(L,1);
        if (!bound) RegisterLuaBindings(L,&contains,1,nullptr);
        lua_getglobal(L,"categories");
        if (lua_isnil(L,-1)) {
            lua_pop(L,1);
            lua_newtable(L);
            lua_pushvalue(L,-1);
            lua_setglobal(L,"categories");
        }
        auto category=MakeLuaCategory(L,client->rules->LookupCategory("SHOWATTACKRETICLE"));
        if (lua_istable(L,-1) && category.Push()) lua_setfield(L,-2,"SHOWATTACKRETICLE");
    }
    if (!widget.Table().Push()) throw LuaRuntimeError("Missing cursor view");
    for (auto& method:methods) {
        lua_pushcfunction(L,method.callback);
        lua_setfield(L,-2,method.name);
    }
    lua_pushlightuserdata(L,&key);
    lua_pushlightuserdata(L,this);
    lua_rawset(L,LUA_REGISTRYINDEX);
}

WorldCursorLua::~WorldCursorLua() {
    auto* L=widget.Table().State();
    lua_pushlightuserdata(L,&key);
    lua_pushnil(L);
    lua_rawset(L,LUA_REGISTRYINDEX);
}

void WorldCursorLua::AttachUnit(UserUnit& unit) const {
    auto* L=widget.Table().State();
    if (unit.Table().State()!=L) return;
    Stack stack{L};
    if (!unit.Table().Push()) return;
    lua_getfield(L,-1,"GetBlueprint");
    if (!lua_isnil(L,-1)) return;
    lua_pop(L,1);
    lua_pushcfunction(L,Invoke<user_query::Blueprint>);
    lua_setfield(L,-2,"GetBlueprint");
}

bool WorldCursorLua::Update() {
    if (orders) {
        for (auto& item:orders->view.selected)
            if (auto* unit=dynamic_cast<UserUnit*>(item.second.Get())) AttachUnit(*unit);
    }
    std::vector<LuaObject> results;
    return widget.Call("OnUpdateCursor",results);                              // 0xc27989
}
} // namespace Moho
