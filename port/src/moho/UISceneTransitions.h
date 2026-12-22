#pragma once
#include "UIScene.h"
#include <functional>

namespace Moho::ui {
// Both setters publish a transition only when the other part of the
// visible-and-active condition was already satisfied.
struct SceneTransitions {
    std::function<void(Scene&)> hide,show;                                     // 0x18ca66c, 0x18ca770
    void SetVisible(Scene& scene,bool state) const {                           // 0xb21380
        if (scene.visible==state) return;
        scene.visible=state;
        if (scene.active) Notify(scene,state);
    }
    void SetActive(Scene& scene,bool state) const {                            // 0xb213c0
        if (scene.active==state) return;
        scene.active=state;
        if (scene.visible) Notify(scene,state);
    }
private:
    void Notify(Scene& scene,bool state) const {
        const auto& callback=state?show:hide;
        if (callback) callback(scene);
    }
};
} // namespace Moho::ui
