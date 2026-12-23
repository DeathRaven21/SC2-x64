#pragma once
#include "HudCommandCost.h"
#include <array>
#include <vector>

namespace Moho {
struct SSTIUnitVariableData;
namespace ui {
struct Element;

// The PC runs the ordinary command slots before inserting abilities.
struct HudCommandSlots {
    struct Member {
        const SSTIUnitVariableData& frame;
        const RUnitBlueprint* blueprint;
        bool teleportation;
    };
    using Names=std::array<std::string,8>;
    static void Update(Scene&,Names&,const std::vector<Member>&,int tick,float fraction,
                       const SEconValue* stored,HudCommandCost& stock,bool keepIcons,
                       const std::function<void(Element&)>& refresh={});       // 0xbc47a0
};
} // namespace ui
} // namespace Moho
