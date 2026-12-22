#pragma once
#include "UIScene.h"
#include "MauiEvent.h"

namespace Moho::ui {
// The visual state at +0x98 is independent of the toggle at +0x95.
inline void SetButtonState(Element& button,int state,const std::function<void(Element&)>& refresh) {
    if (button.buttonState==state) return;
    button.buttonState=state;
    if (refresh) refresh(button);
}

// 0xb102c0 prepares all four textures in argument order, including duplicate
// paths. The packed scene and draw state use the opposite order for over/down.
inline void SetButtonTextures(Element& button,const char* normal,const char* down,
                              const char* over,const char* disabled,
                              const std::function<void(const char*)>& prepare,
                              const std::function<void(Element&)>& refresh) {
    auto& paths=button.style.textures;
    paths[0]=normal;
    paths[1]=over;
    paths[2]=down;
    paths[3]=disabled;
    if (prepare) for (int i:{0,2,1,3}) prepare(paths[i].c_str());
    if (refresh) refresh(button);
}

struct SceneButton {
    ID3DDeviceResources* device=nullptr;
    SceneTextures* textures=nullptr;
    ActionSink actions;
    std::function<bool(Element&,const MauiEvent&)> dispatch;

    void Initialize(Element&) const;                                           // 0xb0fb50
    void SetTexture(Element&,const char* name) const;                          // 0xb0fe90
    void Refresh(Element&) const;                                              // 0xb10000,0xb100e0
    bool Handle(Element&,const MauiEvent&) const;                              // 0xb100f0
    void SetState(Element&,int) const;                                         // 0xb102a0
private:
    void Send(Element&,const MauiEvent&) const;
};
} // namespace Moho::ui
