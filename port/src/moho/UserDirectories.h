#pragma once
#include <functional>
#include <string>

struct lua_State;
namespace Moho {
struct UserDirectoryTransfer {
    std::function<void(const std::wstring&)> createTree;
    std::function<bool(const std::wstring&,const std::wstring&)> move;
    std::function<void(const char*)> log;
};
struct UserDirectories {
    static UserDirectories& Get();
    virtual ~UserDirectories()=default;
    virtual bool Documents(std::wstring&) const=0;
    virtual void Create(const std::wstring&) const=0;

    void MoveLegacy(lua_State*,const UserDirectoryTransfer&) const;            // 0xc4c8f0
    void CreateLegacyTree(lua_State*) const;                                  // 0xaccd20
    std::string Game(lua_State*,const std::string& publisher) const;           // 0xacb810
    std::string Current(lua_State*) const;                                     // 0xacb980
    std::string Legacy(lua_State*) const;                                      // 0xacb9a0
    std::string Screenshots(lua_State*) const;                                 // 0xacc150
};
} // namespace Moho
