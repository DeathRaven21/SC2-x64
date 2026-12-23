#include "HudController.h"
#include "CustomScene.h"
#include "HudTooltip.h"
#include "UISceneConsole.h"

namespace Moho::ui {
void HudController::SetTopVisible(bool state) {
    if (!host.top.scene) return;
    if (host.topRight) host.topRight->SetVisible(false);
    if (host.topLeft) host.topLeft->SetVisible(false);
    host.top.requested=state;
    Transitions().SetVisible(*host.top.scene,state && !host.hidden && !host.replayMode);
}

void HudController::SetIdleVisible(bool state) {
    if (host.controller || !host.idle.scene) return;
    host.idle.requested=state;
    Transitions().SetVisible(*host.idle.scene,state && !host.hidden);
}

void HudController::SetSelectionVisible(bool state) {
    if (host.controller) host.selection.Activate(state);
    else if (!state && host.selection.scene) {
        host.selection.requested=false;
        Transitions().SetVisible(*host.selection.scene,false);
    }
}

void HudController::HideStrategic() {
    auto transition=Transitions();
    if (host.hoverInfo.scene) {
        host.hoverInfo.requested=false;
        transition.SetVisible(*host.hoverInfo.scene,false);
    }
    if (host.strategic.scene) {
        host.strategic.requested=false;
        // The background follows a visible foreground through the hide
        // transition. An already invisible foreground skips both writes.
        if (host.strategic.scene->visible) {
            transition.SetVisible(*host.strategic.scene,false);
            if (host.strategicBackground) transition.SetVisible(*host.strategicBackground,false);
        }
    }
}

void HudController::SetNISActive(bool state) {
    blocked=state;
    if (state) {
        host.construction.Activate(false);
        host.research.Activate(false);
        host.scoreboard.Activate(false);
        DismissMenu();
        HideStrategic();
        host.chat.Activate(false);
        DismissOptions();
        host.saves.Activate(false);
        if (host.worldInput) host.worldInput(false);
        host.objectives.Activate(false);
        if (host.tooltip) host.tooltip->Show(false);
    }
    SetSelectionVisible(!state);
    SetIdleVisible(!state);
    SetTopVisible(!state);
    host.reticle.Activate(!state);
    host.scenes.SetInputDisabled(state);
}

void HudController::RestoreVisibility() {
    if (host.tooltip) host.tooltip->Show(host.tooltip->requested);
    SetTopVisible(host.top.requested);
    host.commands.Activate(host.commands.requested);
    host.construction.Activate(host.construction.requested);
    host.selection.Activate(host.selection.requested);
    host.selection.Refresh();
    host.research.Activate(host.research.requested);
    host.scoreboard.Activate(host.scoreboard.requested);
    host.menu.Activate(host.menu.requested);
    host.transmission.Activate(host.transmission.requested);
    host.objectives.Activate(host.objectives.requested);
    host.reticle.Activate(host.reticle.requested);
    host.hoverInfo.Activate(host.hoverInfo.requested);
    host.strategic.Activate(host.strategic.requested);
    SetIdleVisible(host.idle.requested);
    host.chat.Activate(host.chat.requested);
    host.dialogs.Activate(host.dialogs.requested);
}

void HudController::HideForSummary() {
    host.construction.Activate(false);
    host.research.Activate(false);
    SetTopVisible(false);
    DismissMenu();
    host.scoreboard.Activate(false);
    host.selection.Activate(false);
    host.commands.Activate(false);
    if (host.custom) host.custom->SetVisible(false);
    if (host.tooltip) host.tooltip->Show(false);
    if (host.transmission.scene) host.transmission.Activate(false);
    host.objectives.Activate(false);
    host.reticle.requested=false;
    if (host.controller && host.reticle.scene)
        Transitions().SetVisible(*host.reticle.scene,false);
    host.dialogs.Activate(false);
    HideStrategic();
    SetIdleVisible(false);
    host.movie.Activate(false);
    host.chat.Activate(false);
    host.options.Activate(false);
    host.saves.Activate(false);
    host.replayMenu.Activate(false);
    if (host.replay.scene) {
        host.replay.requested=false;
        Transitions().SetVisible(*host.replay.scene,false);
    }
}
} // namespace Moho::ui
