#include "HudMap.h"
#include "MauiControl.h"
#include "UIScene.h"
#include "UserPrefs.h"

namespace Moho::ui {
bool HudMap::ApplyProfile(const CUserPrefs& prefs) {
    // The PC lookup uses a literal profiles[n] component in this dotted path.
    int profile=prefs.ReadInt("profile.current",0);
    bool show=prefs.ReadBool("profile.profiles["+std::to_string(profile)+"].stratview",false);
    SetMaximized(show);
    return show;
}

void HudMap::SetMaximized(bool show) {
    if (scene) {
        if (auto* e=scene->Find("bg_maximized")) e->SetVisible(show);
        if (auto* e=scene->Find("bg_minimized")) e->SetVisible(!show);
    }
    if (mini) mini->SetHidden(!show);
}
bool HudMap::Maximized() const { return mini && !mini->IsHidden(); }

void HudMap::SetRotateMode(bool show) {
    if (scene) if (auto* e=scene->Find("g_joy_rotate_mode")) e->SetVisible(show);
}
bool HudMap::RotateMode() const {
    auto* e=scene?scene->Find("g_joy_rotate_mode"):nullptr;
    return e && e->visible;
}
} // namespace Moho::ui
