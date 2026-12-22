#include "MovieSystem.h"
#include "AniLuaInternal.h"

namespace Moho {
namespace {
int GetMovieDuration(lua_State* L) { // 0xa73630
    auto* system=static_cast<MovieSystem*>(LuaBindingContext(L));
    auto name=LuaArgument(L,1).ToString();
    lua_pushnumber(L,system ? system->Duration(name) : 0.f);
    return 1;
}
const LuaBinding duration{"GetMovieDuration","GetMovieDuration(localFileName)",ani_lua::Invoke<GetMovieDuration>};
} // namespace

MovieDurationBinding::MovieDurationBinding(LuaInitGroups& groups,MovieSystem* system) // 0xa735d0
    : mDuration(groups.core,duration,"<global>",nullptr,system) {}
} // namespace Moho
