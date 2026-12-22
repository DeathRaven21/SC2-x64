#include "UISceneScripts.h"
#include "DoScript.h"
#include "Localization.h"
#include "LanguageSettings.h"
#include "UIMap.h"
#include "ScriptColor.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};
void Field(lua_State* L,const char* name) {
    lua_pushstring(L,name);
    lua_rawget(L,-2);
}
void Read(const SceneScriptHost& host,LuaObject& target,const char* path,const char* field) {
    auto* L=host.state;
    if (!L || (host.exists && !host.exists(path))) return;
    Stack stack{L};
    lua_newtable(L);
    LuaReference env(L,-1);
    if (!(host.script?host.script(L,path,&env):DoScript(L,path,&env))) return;
    Field(L,field);
    target=LuaObject(L,-1);
}

// Both lookups bypass __index. Test for nil before retrieving the
// second copy for LuaPlus string conversion.
const char* Lookup(lua_State* L,const char* name) {
    if (!lua_istable(L,-1)) return nullptr;
    Field(L,name);
    if (lua_isnil(L,-1)) return nullptr;
    lua_pop(L,1);
    Field(L,name);
    return lua_tostring(L,-1);
}
} // namespace

bool SceneFonts::Load(const SceneScriptHost& host) {
    auto* L=host.state;
    if (!L) return false;
    Stack stack{L};
    lua_newtable(L);
    LuaReference env(L,-1);
    const char* path="/ui/fonts/fonts.lua";
    if (!(host.script?host.script(L,path,&env):DoScript(L,path,&env))) return false;
    const auto name="Fonts_"+LanguageSettings::Get().GetLanguageId();
    Field(L,name.c_str());
    if (lua_isnil(L,-1)) {
        lua_pop(L,1);
        Field(L,"Fonts");
    }
    if (!lua_istable(L,-1)) return false;
    lua_pushnil(L);
    while (lua_next(L,-2)) {
        if (lua_isstring(L,-2) && lua_istable(L,-1)) {
            Field(L,"family");
            const char* family=lua_tostring(L,-1);
            if (family) {
                // Keep numeric family names rooted until their text is copied.
                std::string face(family);
                lua_pop(L,1);
                Field(L,"size");
                int size=LuaArgument(L,-1).ToInteger();
                // Convert a copy of the key to preserve numeric iteration keys.
                lua_pushvalue(L,-3);
                const char* key=lua_tostring(L,-1);
                if (fonts.find(key)==fonts.end()) {
                    CheckMapSize<60>(fonts.size());
                    fonts.emplace(key,Font{std::move(face),size});
                }
                lua_pop(L,1);
            }
            lua_pop(L,1);
        }
        lua_pop(L,1);
    }
    return true;
}

const SceneFonts::Font* SceneFonts::Find(const char* name) const {
    if (!name) return nullptr;
    auto it=fonts.find(name);
    return it==fonts.end()?nullptr:&it->second;
}

void SceneScripts::Initialize(const SceneScriptHost& host) {
    if (host.loadFonts) host.loadFonts();
    else fonts.Load(host);
    Read(host,strings,"/lua/ui/ui_strings.lua","ui_strings");
    Read(host,colors,"/lua/ui/ui_colors.lua","ui_colors");
    if (host.installActions) host.installActions();
}

std::string SceneScripts::Text(const char* key,const char* group) const {
    if (!key) return {};
    auto* L=strings.State();
    if (!L) return key;
    Stack stack{L};
    if (!strings.Push() || !lua_istable(L,-1)) return key;
    if (group) Field(L,group);
    auto* text=Lookup(L,key);
    return text?LOC(L,text):key;
}

unsigned SceneScripts::Color(const char* key) const {
    auto* L=colors.State();
    if (!L || !key) return ~0u;
    Stack stack{L};
    if (!colors.Push()) return ~0u;
    auto* value=Lookup(L,key);
    return value?SCR_Color(std::string(value)):~0u;
}
} // namespace Moho::ui