#include "HudCommandPanel.h"
#include "HudFire.h"

namespace Moho::ui {
void HudCommandPanel::Show(SimConsoleContext& view,bool visible) {
    if (!scene) return;
    requested=visible;
    if (!visible || hidden) {
        transitions.SetVisible(*scene,false);
        if (controller) {
            if (focus) focus(worldFocus);
            if (world) world(true);
            if (input) input(true);
        }
        return;
    }
    if (controller) {
        if (view.selected.empty()) {
            transitions.SetVisible(*scene,false);
            requested=false;
            return;
        }
        if (focus) focus(scene->Find("l_abils"));
        if (world) world(false);
        if (input) input(false);
        auto units=SelectedUserUnits(view);
        if (controllerSlots) controllerSlots(units,false);
        if (auto* label=scene->Find("label_abil_name")) label->SetVisible(false);
    }
    transitions.SetVisible(*scene,true);
}

void HudCommandPanel::Tick(SimConsoleContext& view) {
    if (!scene || !scene->visible) return;
    auto units=SelectedUserUnits(view);
    if (!units.empty()) {
        if (controller) {
            if (controllerSlots) controllerSlots(units,true);
        } else {
            if (common) common(units,true);
            // Common orders can rebuild the ability list.
            if (hasAbilities && hasAbilities() && abilities) abilities(units,true);
        }
    }
    if (controller && !retainFocus && !retainMenu) Show(view,false);
}

void HudCommandPanel::Selection(SimConsoleContext& view,const UserSelection& units) {
    if (controller) {
        if (requested && controllerSlots) controllerSlots(units,false);
    } else {
        if (setup) setup(units);
        if (scene) HudFire{*scene}.Refresh(units);
        Show(view,!units.empty());
    }
}
} // namespace Moho::ui
