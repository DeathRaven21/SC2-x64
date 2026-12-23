#pragma once
#include "GameSessionManager.h"
#include "LuaBinder.h"
#include "SavedGameLaunch.h"
#include "SessionLaunch.h"
#include <functional>
#include <stdexcept>

namespace Moho {

struct SaveLoadError : std::runtime_error {
    SaveLoadError(std::string code,const std::string& message)
        : std::runtime_error(message),mCode(std::move(code)) {}
    std::string mCode;
};

class SavedGameSession {
public:
    explicit SavedGameSession(SessionLaunchQueue& queue) : mQueue(queue) {}

    // The UI owns both the queue and any optional front-end callbacks.
    using Loader=std::function<SavedGameLaunch(const std::string&,lua_State*)>;
    Loader load;
    std::function<void(const char* kind,const char* path,GameSessionManager*,bool useManager)> scenario;
    std::function<std::shared_ptr<GameSessionManager>()> currentManager;
    bool Launch(const std::string& path,lua_State*,std::string& error,std::string& detail);
    int LoadLua(lua_State*);
    // Command-line loading chooses the front-end entry point from the
    // option and only queues the session after that choice has run.
    std::unique_ptr<SessionLaunch> Read(const std::string&,lua_State*);

private:
    SessionLaunchQueue& mQueue;
};

class LoadSavedGameBinding {
public:
    LoadSavedGameBinding(LuaInitGroups&,SavedGameSession&);
private:
    CScrLuaBinder mLoad;
};

} // namespace Moho
