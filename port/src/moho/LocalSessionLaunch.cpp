#include "LocalSessionLaunch.h"
#include "LuaTable.h"
#include "LuaTransfer.h"
#include "gpg/Time.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
std::string Text(const LuaObject& object) {
    auto* L=object.State();
    if (!object.Push()) throw LuaRuntimeError("missing session string");
    auto* s=lua_tostring(L,-1);
    if (!s) {
        lua_pop(L,1);
        throw LuaRuntimeError("invalid session string");
    }
    std::string result=s;
    lua_pop(L,1);
    return result;
}
unsigned Seed(const LuaObject& object) {
    if (LuaIsNil(object)) {
        // Independent origin for local scenarios, sampled on first use.
        static const auto start=gpg::time::GetTicks();                          // 0x18f9c48
        return unsigned(gpg::time::GetTicks())-unsigned(start);
    }
    if (!object.Push()) return 0;
    auto* L=object.State();
    auto value=unsigned(lua_tointeger(L,-1));
    lua_pop(L,1);
    return value;
}
} // namespace

std::unique_ptr<SessionLaunch> CreateLocalSessionLaunch(const LuaObject& setup) {
    auto info=std::make_shared<LaunchInfoNew>();
    info->mUnknown68=0;
    info->mScenarioInfo=LuaEncode(LuaRawField(setup,"scenarioInfo"));
    info->mScenarioMods=LuaEncode(LuaRawField(setup,"scenarioMods"));
    for (LuaTableIterator team(LuaRawField(setup,"teamInfo"));team;++team) {
        info->mArmies.emplace_back();
        info->mTeamInfo.push_back(LuaEncode(team.Value()));
    }
    info->mRandomSeed=Seed(LuaRawField(setup,"RandomSeed"));

    auto launch=std::make_unique<SessionLaunch>();
    launch->mInfo=std::move(info);
    launch->mName=Text(LuaRawField(LuaRawField(setup,"scenarioInfo"),"map"));
    auto record=LuaRawField(setup,"createReplay");
    if (record.Push()) {
        launch->mFlag24=lua_toboolean(record.State(),-1)!=0;
        lua_pop(record.State(),1);
    } else launch->mFlag24=false;
    launch->SetupLocal(Text(LuaRawField(setup,"playerName")).c_str());
    return launch;
}

} // namespace Moho
