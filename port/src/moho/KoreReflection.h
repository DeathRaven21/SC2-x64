#pragma once
#include "gpg/Archive.h"
struct lua_State;

namespace Moho::Kore {

// LuaPlus::LuaState is the engine-visible wrapper. The lower-level
// lua_State descriptor tracks the execution graph separately.
void RegisterReflection();
gpg::RType* LuaStateType();                                                     // 0x4e41e0
gpg::RRef LuaStateRef(lua_State*);                                              // 0x4e4490
lua_State* ReadLuaState(gpg::ReadArchive&,gpg::RRef* owner,bool owned=false);         // 0x4e4630

// One graph per archive and root VM preserves aliases across LuaObjects.
// The caller owns the VM and keeps it alive through the archive session.
class LuaArchive {
public:
    LuaArchive(gpg::WriteArchive&,lua_State* root);
    LuaArchive(gpg::ReadArchive&,lua_State* root);
    ~LuaArchive();
    LuaArchive(const LuaArchive&)=delete;
    LuaArchive& operator=(const LuaArchive&)=delete;
private:
    struct Impl;
    std::unique_ptr<Impl> mImpl;
    friend void RegisterReflection();
};

} // namespace Moho::Kore
