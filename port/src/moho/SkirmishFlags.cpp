#include "SkirmishMenu.h"
#include "FactionFlag.h"

namespace Moho {
std::string SkirmishMenu::ColorFlag(int faction,int index) const {
    return FactionFlag(host.lua,faction,index,host.reader);
}

std::string SkirmishMenu::FactionName(int faction) {
    constexpr const char* names[]{"UEF","Cybran","Illuminate"};
    return unsigned(faction)<3?names[faction]:"";
}
} // namespace Moho
