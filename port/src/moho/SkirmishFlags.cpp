#include "SkirmishMenu.h"
#include "LuaTable.h"

namespace Moho {
std::string SkirmishMenu::ColorFlag(int faction,int index) const {
    auto colors=UICustomAI::ReadFactionColors(host.lua,faction,host.reader);
    int position=0;
    for (LuaTableIterator it(colors);it;++it) {
        if (position++==index) return Text(it.Value(),"ui_flag");
    }
    return {};
}

std::string SkirmishMenu::FactionName(int faction) {
    constexpr const char* names[]{"UEF","Cybran","Illuminate"};
    return unsigned(faction)<3?names[faction]:"";
}
} // namespace Moho
