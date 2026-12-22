#pragma once
#include "UIMap.h"
#include <map>
#include <string>

namespace Moho::ui { struct Element; }
namespace Moho {
struct MatchmakingRows {
    // Controls are borrowed from the current scene. The texture prefixes
    // are copied when the panel resolves its faction backgrounds.
    std::map<int,ui::Element*> names,selected;
    std::map<int,std::string> backgrounds;
    ui::Element*& Name(int player) { return ui::MapSlot<8>(names,player); }      // 0xc47530
    ui::Element*& Selection(int player) { return ui::MapSlot<8>(selected,player); } // 0xc47630
    std::string& Background(int faction) { return ui::MapSlot<32>(backgrounds,faction); } // 0xc476d0
};
} // namespace Moho