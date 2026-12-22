#include "BuildTemplateLua.h"
#include "BuildTemplate.h"
#include "UserWorldInput.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
UserWorldInput* Active(lua_State* L) {
    auto& view=*static_cast<SimConsoleContext*>(LuaBindingContext(L));
    return view.session?view.world:nullptr;
}

int GenerateBuildTemplateFromSelection(lua_State* L) {                         // 0xa46060, 0xa460e0
    if (auto* world=Active(L)) {
        if (auto* placement=world->Services().buildTemplate)
            placement->GenerateFromSelection(world->Orders());
    }
    return 0;
}

int GetActiveBuildTemplate(lua_State* L) {                                     // 0xa46170
    auto* world=Active(L);
    if (!world) return 0;
    lua_newtable(L);
    auto* placement=world->Services().buildTemplate;
    if (!placement) return 1;
    BuildTemplate snapshot=*placement;
    if (snapshot.mTemplate.empty()) return 1;
    lua_pushnumber(L,snapshot.mWidth);
    lua_rawseti(L,-2,1);
    lua_pushnumber(L,snapshot.mHeight);
    lua_rawseti(L,-2,2);
    int i=3;
    for (const auto& entry:snapshot.mTemplate) {
        lua_createtable(L,4,0);
        lua_pushstring(L,entry.name.c_str());
        lua_rawseti(L,-2,1);
        lua_pushnumber(L,float(int(entry.index)));
        lua_rawseti(L,-2,2);
        lua_pushnumber(L,entry.offset.x);
        lua_rawseti(L,-2,3);
        lua_pushnumber(L,entry.offset.z);
        lua_rawseti(L,-2,4);
        lua_rawseti(L,-2,i++);
    }
    return 1;
}

int SetActiveBuildTemplate(lua_State* L) {                                     // 0xa464c0
    auto* world=Active(L);
    if (!world || !lua_istable(L,1)) return 0;
    auto* placement=world->Services().buildTemplate;
    int count=int(LuaLength(L,1));
    if (!placement || count<3) return 0;
    BuildTemplate next;
    LuaArgument source(L,1);
    next.mWidth=gpg::LoadX87(source.RawGetI(1).ToNumber());
    next.mHeight=gpg::LoadX87(source.RawGetI(2).ToNumber());
    lua_pop(L,2);
    for (int i=3;i<=count;++i) {
        auto item=source.RawGetI(i);
        if (item.Type()==LUA_TTABLE && LuaLength(L,-1)>=4) {
            const char* name=item.RawGetI(1).ToString();
            unsigned index=unsigned(item.RawGetI(2).ToInteger());
            float z=gpg::LoadX87(item.RawGetI(4).ToNumber());
            float x=gpg::LoadX87(item.RawGetI(3).ToNumber());
            next.Add({{x,0,z},index,name?name:""});
            lua_pop(L,4);
        }
        lua_pop(L,1);
    }
    if (!next.mTemplate.empty()) *placement=next;
    return 0;
}

int ClearBuildTemplates(lua_State* L) {                                        // 0xa46930, 0xa469b0
    if (auto* world=Active(L)) {
        if (auto* placement=world->Services().buildTemplate) placement->ClearTemplate();
    }
    return 0;
}

const LuaBinding bindings[]={
    {"GenerateBuildTemplateFromSelection","generate and enable build templates from the current selection.",GenerateBuildTemplateFromSelection},
    {"GetActiveBuildTemplate","get active build template back to lua.",GetActiveBuildTemplate},
    {"SetActiveBuildTemplate","set this as an active build template.",SetActiveBuildTemplate},
    {"ClearBuildTemplates","clear and disable the build templates.",ClearBuildTemplates}
};
} // namespace

BuildTemplateBindings::BuildTemplateBindings(LuaInitGroups& groups,SimConsoleContext& view)
    : mGenerate(groups.user,bindings[0],"<global>",nullptr,&view),
      mGet(groups.user,bindings[1],"<global>",nullptr,&view),
      mSet(groups.user,bindings[2],"<global>",nullptr,&view),
      mClear(groups.user,bindings[3],"<global>",nullptr,&view) {}

void RegisterBuildTemplateLua(lua_State* L,SimConsoleContext& view) {
    RegisterLuaBindings(L,bindings,4,&view);
}
} // namespace Moho
