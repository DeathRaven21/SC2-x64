#include "ScenarioInfo.h"
#include "Disk.h"
#include "DoScript.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho {

LuaObject ReadScenarioInfo(lua_State* L,const std::string& path) {
    auto* files=DISK_GetFileSystem();
    if (!files || !files->GetInfo(path.c_str())) return LuaNil(L);

    // Only the two scripts share this table. A previous map's ScenarioInfo
    // in globals must never supply the result for this one.
    lua_newtable(L);
    LuaReference environment(L,-1);
    LuaObject root(L,-1);
    lua_pop(L,1);
    DoScript(L,"/lua/dataInit.lua",&environment);
    DoScript(L,path.c_str(),&environment);
    return LuaRawField(root,"ScenarioInfo");
}

} // namespace Moho
