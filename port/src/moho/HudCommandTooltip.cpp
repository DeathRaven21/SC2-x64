#include "HudCommandTooltip.h"
#include "AbilityBlueprint.h"
#include "HudReticle.h"
#include "Localization.h"
#include "LuaTable.h"
#include "UIScene.h"

namespace Moho::ui {
void HudCommandTooltip::Enter(Scene* panel,bool requested,const Element* sender,
                              const std::string& action,const Source& input) {
    if (!sender || !panel || !requested) return;
    auto* plain=panel->Find("grp_command_ttip");
    auto* price=panel->Find("grp_cmd_res_ttip");
    if (!plain || !price) return;
    price->SetVisible(false);
    const bool extra=action=="xtra";
    auto* ability=extra?input.ability:nullptr;
    std::string name=extra?input.command:action;
    if (ability) name=ability->mBlueprintId;
    if (!extra && name=="RULEUCC_Attack" && input.cannon) name="unitcannon_fire";

    std::string title;
    if (ability) {
        bool alternate=input.activated && ability->mCommandType==EACT_Toggle &&
                       !ability->mActivatedDisplayName.empty();
        title=alternate?ability->mActivatedDisplayName:ability->mDisplayName;
    } else if (!name.empty()) {
        auto entry=LuaRawField(orders,name.c_str());
        title=HudOrderValue(entry,"name").value_or("");
    }
    if (extra && title.empty()) {
        plain->SetVisible(false);
        return;
    }
    float mass=0,energy=0;
    bool quoted=extra && HudCommandCost::Quote(name,ability,input.first,input.count,mass,energy);
    plain->SetVisible(!quoted);
    if (quoted) {
        price->SetVisible(true);
        stock.nuke=!ability && name=="RULEUCC_SiloBuildNuke";
        stock.antiNuke=!ability && name=="RULEUCC_SiloBuildAntiNuke";
        stock.emp=!ability && name=="RULEUCC_SiloBuildEMP";
        stock.redirect=!ability && name=="RULEUCC_SiloBuildRedirectNuke";
        stock.Present(*panel,mass,energy,input.balance,color);
    }

    if (!extra && name.empty()) return;
    auto* label=panel->Find(quoted?"label_rsc_tooltip":"label_order_tooltip");
    if (!label) return;
    auto key=HudOrderValue(keys,name.c_str()).value_or("");
    auto text=LOC_Fallback(LOC(orders.State(),title.c_str()));
    label->style.text=key.empty()?text:"["+key+"] "+text;
    if (extra) {
        if (auto* bg=panel->Find(quoted?"img_rsc_tooltip_bg":"img_order_tooltip_bg"))
            label->order=int(unsigned(bg->order)+1);
        label->SetVisible(true);
    }
}
} // namespace Moho::ui
