#pragma once

namespace Moho {
class CMauiControl;
class CUserPrefs;
namespace ui {
class Scene;

// The HUD and miniature world view are both borrowed from the active player.
struct HudMap {
    Scene* scene=nullptr;                                                      // 0x18f3d98
    CMauiControl* mini=nullptr;                                                // 0x18f3dac
    bool ApplyProfile(const CUserPrefs&);                                      // 0xbe3880
    void SetMaximized(bool);                                                   // 0xbe4b00
    bool Maximized() const;                                                    // 0xbe4b70
    void SetRotateMode(bool);                                                  // 0xbe4b90
    bool RotateMode() const;                                                   // 0xbe4bc0
};
} // namespace ui
} // namespace Moho
