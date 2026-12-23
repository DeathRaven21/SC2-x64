#pragma once
#include "GameTime.h"
#include "SpecialFileLua.h"
#include <optional>

namespace Moho {
// The frontend requests campaign and skirmish slots separately. An account
// may be absent even while an ordinary local profile is active.
class SaveLoadFiles {
    lua_State* state;
    SpecialFileServices& storage;
public:
    using Account=std::function<std::optional<std::string>()>;
    SaveLoadFiles(lua_State* L,SpecialFileServices& host,Account current={})
        : state(L),storage(host),account(std::move(current)) {}
    Account account;
    const GameDateTime::Source* clock=nullptr;

    std::string Path(const std::string& name,bool campaign,bool profileOnly=false) const; // 0xc8f430
    std::string Latest(bool campaign) const;                                   // 0xc8d2b0
    std::string Date(const std::string& path) const;                           // 0xc8fcb0
    void Enumerate(bool campaign,SpecialFileIndex&,std::string& root,std::string& extension) const;
    std::string Profile() const;
    bool Matches(const std::string& filename,bool campaign) const;
    bool Stat(const std::string& path,DiskFileInfo& result) const;
};
} // namespace Moho
