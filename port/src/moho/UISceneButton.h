#pragma once
#include "UIScene.h"

namespace Moho::ui {
// The visual state at +0x98 is independent of the toggle at +0x95.
inline void SetButtonState(Element& button,int state,const std::function<void(Element&)>& refresh) {
    if (button.buttonState==state) return;
    button.buttonState=state;
    if (refresh) refresh(button);
}

// 0xb102c0 queues all four textures in order, including duplicate paths.
inline void SetButtonTextures(Element& button,const char* normal,const char* over,
                              const char* down,const char* disabled,
                              const std::function<void(const char*)>& prepare,
                              const std::function<void(Element&)>& refresh) {
    auto& paths=button.style.textures;
    paths[0]=normal;
    paths[1]=over;
    paths[2]=down;
    paths[3]=disabled;
    if (prepare) for (int i=0;i<4;++i) prepare(paths[i].c_str());
    if (refresh) refresh(button);
}
} // namespace Moho::ui
