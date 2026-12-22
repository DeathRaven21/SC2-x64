#pragma once
#include "AudioEvent.h"
#include "FrontendSession.h"
#include "UIScene.h"
#include <functional>
#include <memory>

struct GSMGameData;
namespace Moho {
namespace ui { class SceneMovie; }

// The frontend layer supplies the default controller focus. Scene ownership
// stays with the stack, which also owns the movie control.
class UIFrontEnd {
public:
    UIFrontEnd();                                                             // 0xc49e90
    ~UIFrontEnd()=default;                                                    // 0xc49f80
    UIFrontEnd(const UIFrontEnd&)=delete;
    UIFrontEnd& operator=(const UIFrontEnd&)=delete;

    ui::Element layer;
    std::shared_ptr<FrontendSession> sessions=std::make_shared<FrontendSession>();
    SoundHandle sound;
    ui::Scene* background=nullptr;
    ui::Scene* rings=nullptr;
    bool profileChanged=false,networkLost=false,dlcEnabled=false;             // +0xc0,+0xc1,+0xc3
    std::function<ui::SceneMovie*(ui::Element&)> movie;

    bool Active() const { return active; }                                     // 0xc49e50
    void SetActive(bool value) { active=value; }                               // 0xc4adf0
    bool Handle(const MauiEvent&) const { return false; }                      // 0xc4ae00
    static void Update() {}                                                   // 0xc4ade0
    static void GameChanged(const GSMGameData&) {}                            // 0xc4a8f0
    void ShowRings(bool);                                                      // 0xc4c180
    void PauseMovie(bool);                                                    // 0xc4ae10, 0xc4ae40
private:
    bool active=false;
};
} // namespace Moho
