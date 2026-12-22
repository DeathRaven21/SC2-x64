#pragma once
#include "UISceneTransitions.h"

namespace Moho {
class UserWorldInput;
struct IGlyphRenderer;

struct WorldViewPanel {
    bool enabled=false;                                                       // 0x18f489c
    bool visible=false;                                                       // 0x18f4974
    ui::Scene* scene=nullptr;                                                // 0x18f48a4
    ui::SceneTransitions events;

    void Show(bool state) {                                                   // 0xc06f30
        visible=state;
        if (enabled && scene) events.SetVisible(*scene,state);
    }
};

struct WorldViewGestures {
    UserWorldInput& input;
    void Draw(IGlyphRenderer&) const;                                         // 0xc20980
    void Cancel();                                                            // 0xc28720
    static void Pause(WorldViewGestures* current,bool paused);                // 0xc28210
    void Hide(WorldViewPanel&);                                               // 0xc28290
    void Show(WorldViewPanel&);                                               // 0xc283f0
private:
    void StopAxes();
};
} // namespace Moho
