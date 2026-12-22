#pragma once
#include "MauiEvent.h"
#include "UIScene.h"

namespace Moho::ui {
// A checkbox has two four-texture banks. A click toggles this control
// independently of any radio group that contains it.
struct SceneCheckbox {
    ID3DDeviceResources* device=nullptr;
    SceneTextures* textures=nullptr;
    ActionSink actions;
    std::function<bool(Element&,const MauiEvent&)> dispatch;

    static void SetTextures(Element&,const std::array<const char*,8>&);        // 0xb112c0
    void Initialize(Element&) const;                                           // 0xb10730
    void SetTexture(Element&,const char* name) const;                          // 0xb10d70
    void Select(Element&,bool checked) const;                                  // 0xb10ed0
    void Refresh(Element&) const;                                              // 0xb10f60,0xb11100
    bool Handle(Element&,const MauiEvent&) const;                              // 0xb11110
    void SetState(Element&,int) const;                                         // 0xb112a0
private:
    void Send(Element&,const MauiEvent&) const;
};
} // namespace Moho::ui