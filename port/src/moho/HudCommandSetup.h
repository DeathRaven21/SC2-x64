#pragma once
#include "HudAbilitySlots.h"

namespace Moho {
class RRuleGameRules;
namespace ui {
struct HudCommandSetup {
    using Units=HudAbilitySlots::Units;
    using Frame=HudAbilitySlots::Frame;
    using Refresh=std::function<void(Element&)>;
    HudAbilitySlots abilities;
    void Select(HudCommandScene&,const Units&,const Frame&,const RRuleGameRules*,
                const std::string& cannonIcon,const Refresh& refresh={});       // 0xbc84f0
    void Tick(HudCommandScene&,const Units&,const Frame&,const RRuleGameRules*,
              const Refresh& refresh={});
private:
    void Update(HudCommandScene&,const Units&,const Frame&,const RRuleGameRules*,
                bool keepIcons,bool includeAbilities,const Refresh&);
};
} // namespace ui
} // namespace Moho
