#pragma once
#include "CustomAIPlayer.h"
#include <functional>
#include <string>
#include <vector>

namespace Moho {
struct CVirtualFileSystem;

struct MatchmakingCatalog {
    using Names=std::vector<std::string>;
    using Reader=std::function<bool(lua_State*,const Names&,const LuaReference*)>;
    Names ranked,oneVsOne,twoVsTwo,threeFFA,fourFFA;

    void Scan(lua_State*,CVirtualFileSystem&,const Reader& reader={});         // 0xc45e00
    static std::string Flag(lua_State*,int faction,int color,
                            const UICustomAI::ScriptReader& reader={});        // 0xc468c0
};
} // namespace Moho