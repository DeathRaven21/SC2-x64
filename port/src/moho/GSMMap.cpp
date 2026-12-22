#include "GameSessionManager.h"
#include "GSMDataCopy.h"
#include "LuaPath.h"
#include "LuaTable.h"
#include "ScenarioInfo.h"
#include "ScriptState.h"
#include <cstring>
extern "C" {
#include <lua.h>
}

namespace {
bool IsFFA(const Moho::LuaObject& team) {
    auto name=Moho::LuaRawField(team,"name");
    if (!name.Push()) return false;
    auto* state=name.State();
    const char* text=lua_tostring(state,-1);
    bool match=text && !_stricmp(text,"FFA");
    lua_pop(state,1);
    return match;
}
} // namespace

bool GameSessionManager::RefreshMap() {
    using namespace Moho;
    std::lock_guard lock(mMutex);
    // The executable also formats a path from the map name, but the
    // actual script reader receives the separately supplied path at +0x7c.
    ScriptState vm;
    auto scenario=ReadScenarioInfo(vm.Get(),mGame.mUnknown64);
    if (LuaIsNil(scenario)) return false;
    auto& count=mGame.mUnknown80;
    count=0;
    auto teams=LuaGetByName(scenario,"Configurations.standard.teams");
    if (LuaIsNil(teams)) return false;
    for (LuaTableIterator team(teams);team;++team) {
        if (!IsFFA(team.Value())) continue;
        auto armies=LuaRawField(team.Value(),"armies");
        for (LuaTableIterator army(armies);army;++army) ++count;
    }
    return true;
}

bool GameSessionManager::UpdateGame(const GSMGameData& game) {
    {
        std::lock_guard lock(mMutex);
        GSMGameData previous;
        Moho::gsm::AssignGame(previous,mGame);
        Moho::gsm::AssignGame(mGame,game);
        if (previous.mUnknown48!=mGame.mUnknown48) RefreshMap();

        // A retained ID gets a notification even if its fields are identical.
        for (const auto& item:mGame.mPlayers) {
            const auto& player=item.second;
            Event event{FindPlayer(previous,player.mUnknown10)
                ? Event::PlayerUpdated:Event::PlayerAdded};
            event.player=&player;
            Notify(event);
        }
        for (const auto& item:previous.mPlayers)
            if (!FindPlayer(mGame,item.second.mUnknown10)) NotifyRemoved(item.second,0);
    }
    Notify(Event(Event::GameChanged));
    return true;
}
