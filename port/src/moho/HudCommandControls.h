#pragma once
#include "UIScene.h"
#include "UnitEnums.h"
#include <functional>

namespace Moho::ui {
// Fixed PC controls are independent of the eight configurable slots.
struct HudCommandControls {
    struct Button { const char* name; unsigned mask; };
    static constexpr Button buttons[]={
        {"orders_move",RULEUCC_Move},{"orders_attack",RULEUCC_Attack},
        {"orders_patrol",RULEUCC_Patrol},{"orders_stop",RULEUCC_Stop},
        {"orders_assist",RULEUCC_Guard},{"orders_firemode",RULEUCC_RetaliateToggle}
    };
    struct AttackIcon {
        bool launcher=false,other=false;
        void Include(bool unitLauncher,bool flag) {
            if (unitLauncher) launcher=true;
            else if (flag) other=true;
        }
        bool Update(Element*,bool& active,const std::string& bitmap) const;       // 0xbc4370
    };
    Scene& panel;
    void SetCommon(unsigned caps,const std::function<void(Element&)>& refresh={}) const; // 0xbc4200
    bool ToggleFire(int button) const;                                          // 0xbcea70
    bool ChooseFire(int button,const std::string& name,
                    const std::function<void(EFireState)>& send) const;           // 0xbce960
    bool ShowTooltip(const std::string& key,
                     const std::function<std::string(const char*,const char*)>& text) const;
    bool HideTooltip() const;                                                   // 0xbcee30
    static bool HideAbilityTooltip(Element* sender,Element* first,Element* second); // 0xbcecb0
};
} // namespace Moho::ui
