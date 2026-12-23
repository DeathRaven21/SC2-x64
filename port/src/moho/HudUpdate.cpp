#include "HudController.h"
#include "GameLightFx.h"
#include "HudTooltip.h"
#include "HudTooltipSettings.h"
#include "UISceneConsole.h"
#include "WldSessionLua.h"
#include "../gpg/FloatMath.h"

namespace Moho::ui {
void HudController::Update(float delta) {
    if (hover && elapsed>=0.f) {
        elapsed+=delta;
        if (elapsed>=HudTooltipSettings::hoverTime) RenderTip();
    }
    if (host.research.requested) host.research.Tick(delta);
    if (host.hasSession) host.top.Tick(delta);
    if (host.tooltip) host.tooltip->Update(delta);
    float step=gpg::LoadX87(delta);
    host.objectives.Tick(step);
    host.transmission.Tick(step);
    host.reticle.Tick(step);
    if (host.hoverInfo.available) host.hoverInfo.Tick(delta);
    host.strategic.Tick(delta);
    if (host.movie.available) host.movie.Tick(delta);
    if (host.commands.available) host.commands.Tick(delta);
    host.scoreboard.Tick(step);
    host.multiplayerSummary.Tick(delta);
    host.dialogs.Tick(step);
    host.chat.Tick(step);
    if (host.hasSession && host.replayMode && !host.replayFinished) host.replay.Tick(delta);
    if (host.lights) host.lights->Tick(step);
}

void HudController::DismissMenu() {
    if (!host.menu.available || (host.options.scene && host.options.scene->visible) || !host.menu.scene) return;
    bool resume=host.menu.requested;
    host.menu.requested=false;
    Transitions().SetVisible(*host.menu.scene,false);
    if (!host.pauseBlocked && resume && host.resume) host.resume();
    if (host.controller) {
        if (host.showGestures) host.showGestures();
        host.scenes.ticks.SetFocus(&layer);
        if (host.worldInput) host.worldInput(true);
    }
}

void HudController::DismissOptions() {
    if (!host.options.available) host.options.Initialize();
    if (host.options.requested) host.options.Activate(false);
}

void HudController::ClearMenus() {
    host.dialogs.Activate(false);
    DismissMenu();
    host.saves.Activate(false);
    DismissOptions();
}

bool HudController::PauseBlocked() {
    if (!host.hasSession) return false;
    if (host.replayMode) {
        if (host.toggleReplayPause) host.toggleReplayPause();
        return true;
    }
    return host.dialogs.requested || host.menu.requested || host.saves.requested || host.options.requested;
}

// A session and its HUD can be replaced in either order. Keep only weak
// links in the session and restore previous behavior after disconnection.
// Rebinding replaces the forwarding target without chaining stale links.
struct HudController::MenuTarget {
    HudController* owner;
    template<class T,T (HudController::*Fn)()> struct Hook {
        std::weak_ptr<MenuTarget> link;
        std::function<T()> previous;
        T operator()() const {
            if (auto live=link.lock();live && live->owner) return (live->owner->*Fn)();
            if (previous) return previous();
            return T();
        }
        static void Bind(std::function<T()>& slot,const std::shared_ptr<MenuTarget>& next) {
            Hook hook{next,{}};
            if (auto* prior=slot.template target<Hook>()) {
                if (auto old=prior->link.lock()) old->owner=nullptr;
                hook.previous=std::move(prior->previous);
            } else hook.previous=std::move(slot);
            slot=std::move(hook);
        }
    };
};

void HudController::BindMenus(WldSessionLua& session) {
    UnbindMenus();
    target=std::make_shared<MenuTarget>();
    target->owner=this;
    MenuTarget::Hook<void,&HudController::ClearMenus>::Bind(session.clearMenus,target);
    MenuTarget::Hook<bool,&HudController::PauseBlocked>::Bind(session.blockPause,target);
}

void HudController::UnbindMenus() {
    if (target) target->owner=nullptr;
    target.reset();
}
} // namespace Moho::ui
