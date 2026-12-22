#include "CameraLua.h"
#include "CameraImpl.h"
#include "CameraList.h"
#include "LuaBinder.h"
#include "ScriptObjectCast.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
CameraImpl& RequireCamera(lua_State* L,int index) {
    return *RequireScriptObject<CameraImpl>(L,index);
}
namespace {
int GetCamera(lua_State* L) {                                                  // 0x9c1730
    auto& list=*static_cast<CameraList*>(LuaBindingContext(L));
    const char* name=lua_tostring(L,1);
    auto* camera=name?list.Find(name):nullptr;
    if (!camera || !camera->Table().PushArgument(L).State()) lua_pushnil(L);
    return 1;
}
} // namespace

void RegisterCameraLookup(lua_State* L,CameraList& cameras) {
    CameraImpl::RegisterReflection();
    LuaInitGroups groups;
    CScrLuaBinder lookup(groups.user,{"GetCamera","GetCamera(name)",GetCamera},
                         "<global>",nullptr,&cameras);
    groups.user.Apply(L);
}
} // namespace Moho
