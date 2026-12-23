#include "HudCommandCost.h"
#include "HudCommandNames.h"
#include "AbilityBlueprint.h"
#include "UnitBlueprint.h"
#include "WeaponBlueprint.h"
#include "UIScene.h"
#include "gpg/Str.h"
#include <cstdlib>

namespace Moho::ui {
namespace {
enum class Charge { Free, Energy, Mass, Movement, Ammunition };
struct Cost {
    Charge type=Charge::Free;
    double mass=0,energy=0;
};
Cost Price(ERuleBPUnitCommandCaps cap,const RAbilityBlueprint* ability,const RUnitBlueprint* first,
           unsigned count) {
    if (!count) return {};
    if (ability) {
        const auto& cost=ability->mResource.mOnActivate;
        auto source=gpg::STR_ToLower(cost.mSourceType.c_str());
        double needed=double(count)*cost.mSourceAmount;
        if (source=="mass") return {Charge::Mass,needed,0};
        if (source=="energy") return {Charge::Energy,0,needed};
        return {};
    }
    if (!first) return {};
    if (cap==RULEUCC_Teleport || cap==RULEUCC_Jump)
        return {Charge::Movement,0,double(count)*first->mGeneral.mMoveEnergyCost};
    const bool defense=cap==RULEUCC_SiloBuildAntiNuke || cap==RULEUCC_SiloBuildRedirectNuke;
    if (defense || cap==RULEUCC_SiloBuildNuke || cap==RULEUCC_SiloBuildEMP) {
        for (auto* weapon:first->mResolvedWeapons) {
            if (!weapon || !(defense?weapon->mAntiNukeWeapon:weapon->mNukeWeapon)) continue;
            const auto& ammo=weapon->mAmmo;
            return {Charge::Ammunition,double(count)*ammo.mMassCost,double(count)*ammo.mEnergyCost};
        }
    }
    return {};
}
} // namespace

bool HudCommandCost::Affordable(const std::string& command,const RAbilityBlueprint* ability,
                                const RUnitBlueprint* first,unsigned count,const SEconValue* stored) {
    if (!stored) return true;
    // The x87 comparisons retain the product until the comparison. Only
    // the two-resource silo check spills its energy subtotal to a float.
    auto cost=Price(HudCommandCap(command),ability,first,count);
    switch (cost.type) {
    case Charge::Mass: return stored->mMass>=cost.mass;
    case Charge::Energy:
    case Charge::Movement: return stored->mEnergy>=cost.energy;
    case Charge::Ammunition: return stored->mMass>=cost.mass && stored->mEnergy>=float(cost.energy);
    default: return true;
    }
}

bool HudCommandCost::Quote(const std::string& command,const RAbilityBlueprint* ability,
                           const RUnitBlueprint* first,unsigned count,float& mass,float& energy) {
    // The displayed quote parses the reflected enum. The enable check
    // above looks up exact case-sensitive command names instead.
    auto cap=RULEUCC_Invalid;
    if (!ability && count) {
        auto* type=gpg::RTYPE_Of<ERuleBPUnitCommandCaps>();
        if (type) type->SetLexical({&cap,type},command.c_str());
    }
    auto cost=Price(cap,ability,first,count);
    if (cost.type==Charge::Free) return false;
    if (cost.type!=Charge::Energy) mass=float(cost.mass);
    if (cost.type!=Charge::Mass) energy=float(cost.energy);
    return true;
}

void HudCommandCost::Update(Scene* panel,bool controller,const SEconValue* stored,
                            const std::function<unsigned(const char*)>& color) const {
    if (!panel || !panel->visible || !stored || controller) return;
    auto* group=panel->Find("grp_cmd_res_ttip");
    if (!group || !group->visible) return;
    auto* mass=panel->Find("label_mass_g2");
    auto* energy=panel->Find("label_energy_g2");
    if (!mass || !energy) return;
    // Costs are read back from the integer prefix of the formatted labels.
    const float m=float(std::atoi(mass->style.text.c_str()));
    const float e=float(std::atoi(energy->style.text.c_str()));
    Paint(*panel,m,e,stored,color);
}

void HudCommandCost::Present(Scene& panel,float m,float e,const SEconValue* stored,
                             const std::function<unsigned(const char*)>& color) const {
    if (auto* mass=panel.Find("label_mass_g2")) mass->style.text=gpg::STR_Printf("%0.0f",double(m));
    if (auto* energy=panel.Find("label_energy_g2")) energy->style.text=gpg::STR_Printf("%0.0f",double(e));
    Paint(panel,m,e,stored,color);
}

void HudCommandCost::Paint(Scene& panel,float m,float e,const SEconValue* stored,
                           const std::function<unsigned(const char*)>& color) const {
    auto tint=[&](bool shortfall) {
        return shortfall && color?color("build_need_resources"):0xffffffffu;
    };
    const unsigned energyTint=tint(stored && e>stored->mEnergy);
    if (auto* mass=panel.Find("label_mass_g2")) mass->style.color=tint(stored && m>stored->mMass);
    if (auto* energy=panel.Find("label_energy_g2")) energy->style.color=energyTint;
    Element* labels[]={panel.Find("label_nuke_g2"),panel.Find("label_anti_nuke_g2"),
                       panel.Find("label_emp_g2"),panel.Find("label_redirect_nuke_g2")};
    for (auto* label:labels) if (label) label->SetVisible(false);
    int active=nuke?0:emp?2:antiNuke?1:redirect?3:-1;
    if (active<0 || !labels[active]) return;
    auto& label=*labels[active];
    label.SetVisible(true);
    const auto& stock=(active&1)?defensive:offensive;
    label.style.text=std::to_string(stock.current)+"/"+std::to_string(stock.capacity);
}
} // namespace Moho::ui
