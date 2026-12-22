#pragma once
#include <functional>
#include <map>
#include <string>
struct lua_State;

namespace Moho::UICustomAI {
using NameFlags=std::map<std::string,bool>;
using RandomIndex=std::function<unsigned(unsigned)>;

// The lobby owns the per-faction reservations for the duration of a session.
struct PlayerNames {
    std::map<int,NameFlags> names;                                              // 0xc81990
    NameFlags& Group(int);                                                      // 0xc819f0
    void Load(lua_State*);                                                      // 0xc7a420
    std::string Pick(int,const RandomIndex& random={});                          // 0xc7ac10
    void Release(int,const std::string&);                                       // 0xc7ad80
};
} // namespace Moho::UICustomAI