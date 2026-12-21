#pragma once
#include "ShaderBindings.h"
#include "ShaderParser.h"
#include <map>
#include <string_view>

struct IDirect3DDevice9;
struct lua_State;

namespace Moho {

struct ShaderPresets {
    using List=ShaderStates;
    using Map=std::map<std::string,List,ShaderNameLess>;
    Map samplers,renderStates;                                                  // +0x80, +0x8c

    bool Load(IDirect3DDevice9*,const char* path);                                // 0x4641f0
    bool Load(IDirect3DDevice9*,const char* path,std::string_view bytes);
    bool Read(IDirect3DDevice9*,lua_State*,int environment);
    void ForcePointFilter(const std::string& name);                              // 0x461d70
};

} // namespace Moho
