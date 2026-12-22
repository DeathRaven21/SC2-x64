#include "SavedGameSession.h"
#include "AniLuaInternal.h"
#include "gpg/Log.h"

namespace Moho {
namespace {
SavedGameLaunch ReadGame(const std::string& path,lua_State* state) {
    SavedGameReader reader(path);
    // The front-end opens the archive at 0xa7a088. The PC Lua entry point
    // omits this step before reading the session, leaving its archive null.
    if (!reader.Open()) throw SaveLoadError("InvalidFormat","InvalidFormat");
    return PrepareSavedGameLaunch(reader,state);
}

int LoadSavedGame(lua_State* state) {
    return static_cast<SavedGameSession*>(LuaBindingContext(state))->LoadLua(state);
}
const LuaBinding loadBinding{"LoadSavedGame","bool LoadSavedGame(filename)",ani_lua::Invoke<LoadSavedGame>};

void Report(const std::string& path,const std::exception& e) {
    gpg::LOG_Printf("Loading save game \"%s\" failed: %s",path.c_str(),e.what());
}
} // namespace

std::unique_ptr<SessionLaunch> SavedGameSession::Read(const std::string& path,lua_State* state) {
    auto saved=load ? load(path,state):ReadGame(path,state);
    auto launch=std::make_unique<SessionLaunch>();
    launch->mName=std::move(saved.mName);
    launch->mInfo=std::move(saved.mInfo);
    launch->mFlag24=saved.mFlag24;
    launch->mReplay=saved.mFlag25;
    launch->mFlag26=saved.mFlag26;
    launch->mClients=std::move(saved.mClients);
    if (saved.mManager)
        launch->mManager=GameSessionManager::Create(saved.mManager->mGame,saved.mManager->mIndex);
    launch->mLocalIndex=saved.mLocalIndex;
    return launch;
}

bool SavedGameSession::Launch(const std::string& path,lua_State* state,
                              std::string& error,std::string& detail) {         // 0xa7a020
    std::unique_ptr<SessionLaunch> launch;
    try {
        launch=Read(path,state);
    } catch (const SaveLoadError& e) {                                          // 0xa7a1b3
        if (e.mCode!="InvalidFormat") Report(path,e);
        error=e.mCode;
        return false;
    } catch (const std::exception& e) {                                         // 0xa7a25d
        Report(path,e);
        detail=e.what();
        return false;
    }
    auto* manager=launch->mManager.get();                                       // 0xa7a209
    bool managed=false;
    if (manager) {
        GSMGameData game;
        manager->ReadGame(game);
        managed=!game.mUnknownDD;
    }
    if (scenario) scenario("scenario",path.c_str(),manager,managed);
    if (!launch->mManager && currentManager) launch->mManager=currentManager();
    mQueue.Begin(std::move(launch));
    return true;
}

int SavedGameSession::LoadLua(lua_State* state) {                               // 0xa784b0
    const char* value=LuaArgument(state,1).ToString();
    const std::string path=value?value:"";
    try {
        auto launch=Read(path,state);
        mQueue.Begin(std::move(launch));
        lua_pushboolean(state,1);
        return 1;
    } catch (const SaveLoadError& e) {                                          // 0xa78617
        Report(path,e);
        lua_pushboolean(state,0);
        lua_pushstring(state,e.mCode.c_str());
        return 2;
    } catch (const std::exception& e) {                                         // 0xa78694
        Report(path,e);
        lua_pushboolean(state,0);
        lua_pushliteral(state,"InternalError");
        lua_pushstring(state,e.what());
        return 3;
    }
}

LoadSavedGameBinding::LoadSavedGameBinding(LuaInitGroups& groups,SavedGameSession& host)
    : mLoad(groups.user,loadBinding,"<global>",nullptr,&host) {}

} // namespace Moho
