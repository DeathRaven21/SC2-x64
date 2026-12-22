#include "MatchmakingCatalog.h"
#include "Disk.h"
#include "DoScript.h"
#include "LuaTable.h"
#include "LuaUtility.h"
#include <utility>
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
struct Stack {
    lua_State* L;
    int top=lua_gettop(L);
    ~Stack() { lua_settop(L,top); }
};
std::string Text(const LuaObject& value) {
    if (!value.State()) return {};
    Stack stack{value.State()};
    if (!value.Push()) return {};
    auto* s=lua_tostring(stack.L,-1);
    return s?s:"";
}
} // namespace

void MatchmakingCatalog::Scan(lua_State* L,CVirtualFileSystem& fs,const Reader& reader) {
    if (!L) return;
    constexpr auto init="/lua/dataInit.lua";
    for (const auto& path:fs.List("/maps","*_scenario.lua",true)) {
        Stack stack{L};
        Names files{fs.Resolve(init),fs.Resolve(path.c_str())};
        auto env=LuaImport(L,init);
        if (reader) reader(L,files,&env);
        else DoScriptFiles(L,fs,std::move(files),&env);
        if (!env.Push() || !lua_istable(L,-1)) continue;
        auto info=LuaRawField(LuaObject(L,-1),"ScenarioInfo");
        if (!LuaIsTable(info) || Text(LuaRawField(info,"type"))!="skirmish") continue;
        auto pos=path.rfind('/');
        if (pos==std::string::npos) continue;
        auto id=path.substr(pos+1);
        id=id.substr(0,id.find("_scenario.lua"));
        auto type=LuaRawField(info,"x360_maptype");
        if (LuaIsNil(type)) continue;
        auto mode=Text(type);
        auto rank=LuaRawField(info,"x360_ranked");
        if (rank.Push() && lua_toboolean(L,-1)) ranked.push_back(id);
        if (mode=="1v1") oneVsOne.push_back(id);
        if (mode=="2v2") twoVsTwo.push_back(id);
        if (mode=="3FFA") threeFFA.push_back(id);
        if (mode=="4FFA") {
            // Four-player free-for-all maps are also two-team candidates.
            twoVsTwo.push_back(id);
            fourFFA.push_back(id);
        }
    }
}

std::string MatchmakingCatalog::Flag(lua_State* L,int faction,int color,
                                     const UICustomAI::ScriptReader& reader) {
    auto choices=UICustomAI::ReadFactionColors(L,faction,reader);
    if (!LuaIsTable(choices)) return {};
    int index=0;
    for (LuaTableIterator it(choices);it;++it,++index)
        if (index==color) return Text(LuaRawField(it.Value(),"ui_flag"));
    return {};
}
} // namespace Moho