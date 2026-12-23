#include "HudController.h"
#include "CustomScene.h"
#include "GameLightFx.h"
#include "HudTooltip.h"
#include "SessionExit.h"
#include "UISceneConsole.h"
#include "UserResearch.h"

namespace Moho::ui {
// Scene display and exit hooks are plain functions. Resolve the live HUD
// on the UI thread so a saved scene callback cannot retain a dead owner.
thread_local HudController* HudController::current=nullptr;

HudController::~HudController() {
    UnbindMenus();
    if (initialized) Shutdown();
    else if (researchOnly) ShutdownResearch();
}

void HudController::OnExit(int reason) {
    if (current) current->Exit(reason);
}

void HudController::OnUpdate() {
    if (current) current->Refresh();
}

SceneTransitions HudController::Transitions() const {
    return {
        [this](Scene& scene) { if (current==this) current->SceneHidden(&scene); },
        [this](Scene& scene) { if (current==this) current->SceneShown(&scene); }
    };
}

void HudController::RegisterUpdate() {
    host.defaultLayer=&layer;
    if (auto* display=host.scenes.host.display) display->RegisterUpdate(OnUpdate);
}

void HudController::UnregisterUpdate() {
    host.defaultLayer=nullptr;
    if (auto* display=host.scenes.host.display) display->UnregisterUpdate(OnUpdate);
}

void HudController::Initialize() {
    if (initialized) return;
    if (researchOnly) ShutdownResearch();
    initialized=true;
    auto& ui=host.scenes;
    ui.textures.collecting=true;
    ui.ticks.SetFocus(&layer);
    host.strategic.Initialize();
    host.construction.Initialize();
    host.selection.Initialize();
    host.top.Initialize();
    host.research.Initialize();
    host.hoverInfo.Initialize();
    host.commands.Initialize();
    host.groups.Initialize();
    if (host.tooltipPanel.initialize) host.tooltipPanel.Initialize();
    else if (host.tooltip) host.tooltip->Initialize();
    host.transmission.Initialize();
    host.objectives.Initialize();
    host.reticle.Initialize();
    host.scoreboard.Initialize();
    host.idle.Initialize();
    host.menu.Initialize();
    host.movie.Initialize();
    host.campaignSummary.Initialize();
    host.chat.Initialize();
    host.options.Initialize();
    host.saves.Initialize();
    host.challenge.Initialize();
    host.replayMenu.Initialize();
    host.replay.Initialize();
    if (host.exiting) {
        host.exiting->Subscribe(OnExit);
        host.exiting->SubscribeGame(GameChanged);
    }
    host.dialogs.Initialize();
    ui.actions.Bind("ShowToolTip",[this](Element& item,const MauiEvent&,const std::string& text) {
        return ShowTip(item,text);
    });
    ui.actions.Bind("HideToolTip",[this](Element&,const MauiEvent&,const std::string&) {
        return HideTip();
    });
    current=this;
}

void HudController::Activate() {
    auto& ui=host.scenes;
    ui.textures.Finalize(ui.host.device,host.textureReady);
    host.options.Refresh();
    if (host.saveOptions) host.saveOptions(true,true);
    RegisterUpdate();
    loadingSave=false;
    if (host.lights && host.focusArmy) {
        if (auto* army=host.focusArmy()) host.lights->SetDefaultColor(army->mVariable.mPlayerColor);
    }
}

void HudController::Refresh() {
    host.construction.Refresh();
    host.research.Refresh();
    host.idle.Refresh();
    host.commands.Refresh();
}

void HudController::Shutdown() {
    UnbindMenus();
    if (!initialized) return;
    initialized=false;
    if (host.exiting) {
        host.exiting->Unsubscribe(OnExit);
        host.exiting->UnsubscribeGame(GameChanged);
    }
    auto& ui=host.scenes;
    ui.actions.Unbind("ShowToolTip");
    ui.actions.Unbind("HideToolTip");
    if (current==this) current=nullptr;
    ui.ticks.SetFocus(nullptr);
    host.construction.Shutdown();
    host.top.Shutdown();
    host.research.Shutdown();
    host.menu.Shutdown();
    host.scoreboard.Shutdown();
    host.selection.Shutdown();
    host.commands.Shutdown();
    if (host.groups.shutdown) host.groups.Shutdown();
    else {
        ui.actions.Unbind("GroupsJoystickButtonHandler");
        ui.stack.Remove("group_selection");
    }
    UnregisterUpdate();
    if (host.custom) host.custom->Shutdown();
    if (host.tooltipPanel.shutdown) host.tooltipPanel.Shutdown();
    else if (host.tooltip) host.tooltip->Shutdown();
    host.transmission.Shutdown();
    host.objectives.Shutdown();
    host.reticle.Shutdown();
    host.dialogs.Shutdown();
    host.hoverInfo.Shutdown();
    host.strategic.Shutdown();
    host.idle.Shutdown();
    host.campaignSummary.Shutdown();
    host.chat.Shutdown();
    host.options.Shutdown();
    host.saves.Shutdown();
    host.multiplayerSummary.Shutdown();
    host.movie.Shutdown();
    host.replayMenu.Shutdown();
    host.replay.Shutdown();
    blocked=false;
    ui.SetInputDisabled(false);
    ui.textures.Release();
    ui.textures.ClearPending();
    hover=nullptr;
    elapsed=-1;
}

void HudController::InitializeResearch() {
    if (initialized || researchOnly) return;
    researchOnly=true;
    host.scenes.ticks.SetFocus(&layer);
    host.research.Initialize();
    current=this;
    RegisterUpdate();
}

void HudController::ShutdownResearch() {
    if (!researchOnly) return;
    UnbindMenus();
    researchOnly=false;
    host.scenes.ticks.SetFocus(nullptr);
    host.research.Shutdown();
    UnregisterUpdate();
    if (current==this) current=nullptr;
}
} // namespace Moho::ui
