#include "ConstructionInput.h"
#include "ArmyVariableData.h"
#include "Localization.h"
#include "UnitBlueprint.h"
#include "WeaponBlueprint.h"
#include "gpg/Str.h"

namespace Moho::ui {
namespace {
void Label(const ConstructionController::Updates& view,Element& item,const std::string& text) {
    if (view.label) view.label(item,text);
    else item.style.text=text;
}
} // namespace

// Controller labels quote one item. The PC tooltip instead folds the
// selection into its costs and formats the duration as minutes and seconds.
void ConstructionInput::RefreshCosts() {
    if (!panel.scene || !panel.host.controller || !hovered) return;
    auto* unit=panel.CurrentBuilder(client);
    if (!unit || !unit->mBlueprint) return;
    auto* builder=unit->mBlueprint->AsUnit();
    unsigned army=unsigned(client.view.army);
    if (!builder || army>=client.armies.size() || !client.armies[army]) return;
    auto stored=client.armies[army]->mEconomy.mValues[0];
    float energy=1,mass=1,duration=1;
    if (!builder->mBuild.mExcludedBuildModifiers.mSet.Contains(unsigned(hovered->mBlueprintOrdinal))) {
        auto& values=unit->mUnitVariable.mAttributes.mValues;
        energy=values[21];
        mass=values[22];
        duration=values[23];
    }
    auto& economy=hovered->mEconomy;
    auto price=[&](const char* name,float amount,float scale,float supply) {
        if (auto* item=panel.scene->Find(name)) {
            Label(radial.updates,*item,gpg::STR_Printf("%0.0f",double(amount)*scale));
            item->style.color=supply>=amount*scale ? 0xffffffffu :
                (color ? color("build_need_resources") : 0xffff0000u);
        }
    };
    price("label_mass_cost",economy.mMassValue,mass,stored.mMass);
    price("label_energy_cost",economy.mEnergyValue,energy,stored.mEnergy);
    if (auto* item=panel.scene->Find("label_time_cost"))
        Label(radial.updates,*item,gpg::STR_Printf("%0.0f",double(economy.mBuildTime)*duration));
}

bool ConstructionInput::Select(Element& item) {
    auto* scene=panel.scene;
    if (!scene) return true;
    for (unsigned i=0;i<panel.radialItems.size();++i) {
        auto* slot=scene->Find(("item_"+std::to_string(i+1)).c_str());
        if (!slot) continue;
        auto* unit=panel.CurrentBuilder(client);
        auto* bp=panel.radialItems[i];
        if (slot!=&item || !unit || !bp) continue;
        hovered=bp;
        RefreshCosts();
        auto label=[&](const char* name,const std::string& text) {
            if (auto* e=scene->Find(name)) Label(radial.updates,*e,LOC(panel.host.lua,text.c_str()));
        };
        label("label_unit_name",bp->mDisplay.mDisplayName);
        label("label_unit_descript",bp->mDescription);
        if (auto* pane=scene->Find("infopane_main")) pane->SetVisible(true);
        auto number=[&](const char* name,float value) {
            if (auto* e=scene->Find(name)) Label(radial.updates,*e,gpg::STR_Printf("%0.0f",double(value)));
        };
        // The label called DPS actually takes the highest damage value.
        // Both maxima ignore initially disabled weapons.
        float damage=0,range=0;
        for (auto* weapon:bp->mResolvedWeapons) if (weapon && !weapon->mInitiallyDisabled) {
            if (weapon->mDamage>damage) damage=weapon->mDamage;
            if (weapon->mMaxRadius>range) range=weapon->mMaxRadius;
        }
        number("label_health_val",bp->mDefense.mMaxHealth);
        number("label_dps_val",damage);
        number("label_movespeed_val",bp->mPhysics.mMaxSpeed);
        number("label_weaprange_val",range);
    }
    return true;
}

bool ConstructionInput::Deselect() {
    hovered=nullptr;
    if (auto* scene=panel.scene) {
        for (auto* key:{"label_mass_cost","label_energy_cost"}) if (auto* e=scene->Find(key)) {
            Label(radial.updates,*e,"---");
            e->style.color=0xffffffffu;
        }
        if (auto* e=scene->Find("label_time_cost")) Label(radial.updates,*e,"---");
        if (auto* pane=scene->Find("infopane_main")) pane->SetVisible(false);
    }
    return true;
}
} // namespace Moho::ui
