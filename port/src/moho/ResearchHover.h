#pragma once
#include "UISceneTransitions.h"

namespace Moho::ui {
// PC objective jumps and ordinary mouse hover both show a research overlay.
// Only the jump retains a selection. The controller redirects the jump to focus.
struct ResearchHover {
    Scene* tree=nullptr;
    Scene* tip=nullptr;
    Element* current=nullptr;
    LayerList controls;
    SceneTransitions transitions;
    std::function<void(Element*)> focus;
    bool controller=false;

    Scene* Panel() const { return tree; }                                       // 0xbf8060
    Scene* Tooltip() const { return tip; }                                      // 0xbf8070
    void Select(Element&);                                                     // 0xc002f0
    void Clear(const Element* next);                                           // 0xc00440
    void Hide();                                                               // 0xc00220
    bool HideTooltip() { Hide();return true; }                                 // 0xc02980
    void Enter(Element&);
private:
    Element* Overlay(const Element&) const;
};
} // namespace Moho::ui
