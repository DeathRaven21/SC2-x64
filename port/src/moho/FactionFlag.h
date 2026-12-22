#pragma once
#include "CustomAIPlayer.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
// Both 0xc799a0 and 0xc09d60 use the iterator position in FactionColors,
// independently of the key stored with the color.
inline std::string FactionFlag(lua_State* L,int faction,int index,
                               const UICustomAI::ScriptReader& reader={}) {
    auto colors=UICustomAI::ReadFactionColors(L,faction,reader);
    int position=0;
    for (LuaTableIterator it(colors);it;++it) {
        if (position++!=index) continue;
        auto field=LuaRawField(it.Value(),"ui_flag");
        if (!field.Push()) return {};
        auto* text=lua_tostring(field.State(),-1);
        std::string result=text?text:"";
        lua_pop(field.State(),1);
        return result;
    }
    return {};
}
} // namespace Moho
