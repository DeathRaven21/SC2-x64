#pragma once
#include "GameSessionManager.h"
#include "LuaBinder.h"
#include "SavedGameWriter.h"
#include "SessionGroups.h"
#include "SpecialDirectories.h"

namespace Moho {

// A user session supplies current header and game data. The request owns its
// open archive and the Lua callback until SimSaveDriver returns completion.
struct SavedGameRequests {
    SpecialDirectories& paths;
    const UserEntityMap& entities;
    std::function<SSavedGameHeader()> header;
    std::function<void(std::shared_ptr<ISimSaveRequest>)> queue;
    std::shared_ptr<const GameSessionManager> manager;
    SavedGameWriter::Callback completed;                                       // 0xc90d70
    // Optional host for CreateDirectoryW. Return zero or a Win32 error code.
    std::function<unsigned(const std::wstring&)> createDirectory;

    void UseDriver(SimSaveDriver&);
    bool Save(lua_State*,const std::string& path);                             // 0xa79c10
    int SaveLua(lua_State*);                                                  // 0xa793f0

private:
    bool Create(const std::string&) const;
    bool Begin(const std::string&,const std::string&,LuaObject,SavedGameWriter::Callback);
};

class InternalSaveGameBinding {
public:
    InternalSaveGameBinding(LuaInitGroups&,SavedGameRequests&);
private:
    CScrLuaBinder mSave;
};

} // namespace Moho
