#include "HoverExperience.h"
#include "LuaTable.h"
extern "C" {
#include <lua.h>
}

namespace Moho::ui::hover {
Rank Experience(const LuaObject& module,const std::string& type,unsigned points) {
    Rank result;
    auto table=LuaRawField(module,"Experience");
    auto spec=LuaRawField(table,type.c_str());
    auto values=LuaRawField(spec,"ExperienceToLevel");
    Levels levels;
    if (LuaIsTable(values)) {
        for (LuaTableIterator i(values);i;++i) {
            if (!i.Value().Push()) continue;
            auto* state=i.Value().State();
            auto value=int(lua_tointeger(state,-1));
            lua_pop(state,1);
            Insert(levels,levels.end(),value);
        }
    }
    // The list merge compares signed ints (0xc1c871). The rank walk
    // compares the same words to the player's unsigned XP (0xc1c17a).
    levels.sort();                                                             // 0xc1c440
    for (auto level:levels) {
        result.upper=unsigned(level);
        if (points<result.upper) break;
        result.lower=result.upper;
        ++result.level;
    }
    return result;
}
} // namespace Moho::ui::hover
