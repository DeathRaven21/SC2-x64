#include "HudCommandControls.h"
#include "UISceneButton.h"
#include <array>

namespace Moho::ui {
bool HudCommandControls::AttackIcon::Update(Element* button,bool& active,const std::string& bitmap) const {
    const bool show=launcher && !other;
    if (!button || active==show) return false;
    const std::string prefix="/textures/ui/common/icons/orders/pc_"+(show?bitmap:"attack");
    SetButtonTextures(*button,(prefix+"_u.dds").c_str(),(prefix+"_w.dds").c_str(),
                      (prefix+"_o.dds").c_str(),(prefix+"_d.dds").c_str(),{},{});
    active=show;
    return true;
}

void HudCommandControls::SetCommon(unsigned caps,const std::function<void(Element&)>& refresh) const {
    // Look up the six buttons before the first notification. Reset all
    // of them, then enable just those in the selection's common mask.
    std::array<Element*,std::size(buttons)> found;
    for (unsigned i=0;i<found.size();++i) found[i]=panel.Find(buttons[i].name);
    auto apply=[&](Element* control,bool enabled) {
        if (!control) return;
        control->enabled=enabled;
        if (refresh) refresh(*control);
    };
    for (auto* control:found) apply(control,false);
    for (unsigned i=0;i<found.size();++i)
        if (caps&buttons[i].mask) apply(found[i],true);
}

bool HudCommandControls::ToggleFire(int button) const {
    if (button==1)
        if (auto* e=panel.Find("g_firemode")) e->SetVisible(!e->visible);
    return true;
}

bool HudCommandControls::ChooseFire(int button,const std::string& name,
                                    const std::function<void(EFireState)>& send) const {
    if (button==1) {
        if (send) {
            if (name=="return_fire") send(FIRESTATE_ReturnFire);
            else if (name=="hold_ground") send(FIRESTATE_HoldGround);
            else if (name=="hold_fire") send(FIRESTATE_HoldFire);
        }
        if (auto* group=panel.Find("g_firemode")) group->SetVisible(false);
        HideTooltip();
    }
    return true;
}

bool HudCommandControls::ShowTooltip(const std::string& key,
        const std::function<std::string(const char*,const char*)>& text) const {  // 0xbced40
    auto* label=panel.Find("label_order_tooltip");
    auto* group=panel.Find("grp_command_ttip");
    if (group && label) {
        group->SetVisible(true);
        label->style.text=text?text("commands_menu",key.c_str()):key;
    }
    return true;
}

bool HudCommandControls::HideTooltip() const {
    if (auto* group=panel.Find("grp_command_ttip")) group->SetVisible(false);
    return true;
}

bool HudCommandControls::HideAbilityTooltip(Element* sender,Element* first,Element* second) {
    if (sender) {
        if (first) first->SetVisible(false);
        if (second) second->SetVisible(false);
    }
    return true;
}
} // namespace Moho::ui
