#include "ResearchNavigation.h"
#include "UISceneNavigation.h"
#include <cstdlib>

namespace Moho::ui {
void ResearchNavigation::Tick() {
    auto step=[this](bool forward) {
        if (tree) if (auto* group=tree->Find("rg_unit_type")) radio.Step(*group,forward);
    };
    if (previous) { step(false);previous=false; }
    if (next) { step(true);next=false; }
    if (dirty) {
        Refresh();
        // 0xbfb400 leaves the dirty flag set while the panel is closed.
        if (open) dirty=false;
        if (rebuild) rebuild();
    }
    if (refresh && open) {
        if (controller && tree && focused==tree->Find("rg_unit_type") && tooltip) tooltip();
        refresh=false;
    }
}

bool ResearchNavigation::Button(Element& source,const MauiEvent& event) {
    if (event.type!=MET_JoystickButtonRelease) return true;
    switch (event.button) {
    case EMJB_B: if (close) close();break;
    case EMJB_A:
        if (source.kind==Kind::Button && source.enabled && purchase) purchase(source);
        break;
    case EMJB_LeftShoulder: Previous();break;
    case EMJB_RightShoulder: Next();break;
    case EMJB_Start: if (pause) pause();break;
    default: break;
    }
    return true;
}

bool ResearchNavigation::Analog(Element& source,const MauiEvent& event) {
    // Only the horizontal dead zone is gated on the left stick in the game.
    if ((event.axis==EMJA_LeftThumbstick && std::abs(int(event.joystickX))>7849) ||
        std::abs(int(event.joystickY))>7849) {
        auto* target=Navigate(&source,7,event.joystickX,event.joystickY,45.f,2,true);
        if (focus) focus(target);
        return true;
    }
    if (event.axis!=EMJA_LeftTrigger && event.axis!=EMJA_RightTrigger) return false;
    const bool forward=event.axis==EMJA_RightTrigger;
    bool& down=forward?rightDown:leftDown;
    if (down) {
        if (event.trigger<50) down=false;
    } else if (event.trigger>200) {
        if (switchFaction) switchFaction(forward);
        down=true;
    }
    return true;
}

bool ResearchNavigation::Faction(bool forward,int key) {
    if (!controller && key!=1) return false;
    if (switchFaction) switchFaction(forward);
    return true;
}
} // namespace Moho::ui
