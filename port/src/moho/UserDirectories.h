#pragma once
#include <string>

struct lua_State;
namespace Moho {
struct UserDirectories {
    static UserDirectories& Get();
    virtual ~UserDirectories()=default;
    virtual bool Documents(std::wstring&) const=0;
    virtual void Create(const std::wstring&) const=0;

    void CreateLegacyTree(lua_State*) const;                                  // 0xaccd20
    std::string Game(lua_State*,const std::string& publisher) const;           // 0xacb810
    std::string Current(lua_State*) const;                                     // 0xacb980
    std::string Legacy(lua_State*) const;                                      // 0xacb9a0
    std::string Screenshots(lua_State*) const;                                 // 0xacc150
};
} // namespace Moho
