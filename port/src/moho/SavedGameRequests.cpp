#include "SavedGameRequests.h"
#include "AniLuaInternal.h"
#include "LuaCallObserver.h"
#include "Path.h"
#include "gpg/Str.h"
#include <utility>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace Moho {
namespace {
int SaveGame(lua_State* L) {
    return static_cast<SavedGameRequests*>(LuaBindingContext(L))->SaveLua(L);
}
const LuaBinding saveBinding{"InternalSaveGame",
    "InternalSaveGame(filename, friendlyname, oncompletion) -- save the current session.",
    ani_lua::Invoke<SaveGame>};

void SaveFailure(lua_State* L,const char* text) {                              // 0xa7cc50
    auto top=lua_gettop(L);
    lua_pushvalue(L,3);
    lua_pushboolean(L,0);
    lua_pushstring(L,text);
    LuaCallback(L,2,0,"SaveGame");
    lua_settop(L,top);
}
} // namespace

void SavedGameRequests::UseDriver(SimSaveDriver& driver) {
    queue=[&driver](std::shared_ptr<ISimSaveRequest> p){ driver.Request(std::move(p)); };
}

bool SavedGameRequests::Create(const std::string& path) const {
    auto folder=gpg::STR_Utf8ToWide(path.c_str());
    unsigned error=createDirectory ? createDirectory(folder)
                    : CreateDirectoryW(folder.c_str(),nullptr) ? 0 : GetLastError();
    return !error || error==ERROR_ALREADY_EXISTS;
}

bool SavedGameRequests::Begin(const std::string& path,const std::string& caption,
                              LuaObject callback,SavedGameWriter::Callback complete) {
    if (!queue || !header || path.empty()) return false;
    auto request=std::make_shared<SavedGameWriter>(path,caption,std::move(callback),std::move(complete));
    if (!request->Begin(header())) return false;
    auto session=CaptureSessionGroups(entities);
    request->WriteSession(session,manager?manager->ForSave():SavedGameManager{});
    queue(std::move(request));
    return true;
}

bool SavedGameRequests::Save(lua_State* L,const std::string& path) {
    if (!Create(paths.SaveGames(L)) || !Create(PATH_AbsoluteDirectory(path.c_str()))) return false;
    try {
        return Begin(path,path,{},completed);
    } catch (const std::exception&) {                                         // 0xa79ff6
        return false;
    }
}

int SavedGameRequests::SaveLua(lua_State* L) {
    if (!Create(paths.SaveGames(L))) return 0;
    const char* path=LuaArgument(L,1).ToString();
    if (!path || !Create(PATH_AbsoluteDirectory(path))) return 0;
    try {
        auto caption=LuaArgument(L,2).ToString();
        Begin(path,caption?caption:"",LuaObject(L,3),{});
    } catch (const std::exception& e) {                                       // 0xa797b9
        SaveFailure(L,e.what());
    }
    return 0;
}

InternalSaveGameBinding::InternalSaveGameBinding(LuaInitGroups& groups,SavedGameRequests& host)
    : mSave(groups.user,saveBinding,"<global>",nullptr,&host) {}               // 0x108cfd0

} // namespace Moho
