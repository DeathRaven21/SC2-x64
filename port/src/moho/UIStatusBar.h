#pragma once
#include "QuadPrimitives.h"
#include "UIScene.h"

namespace Moho::ui {

// A PC status bar can crop a texture along an axis, draw an untextured
// sector, or turn two half-width samples of the orders clock texture.
struct UIStatusBar {
    int direction=1;
    bool adjustUV=false;
    gpg::Rect2f uv{0,0,1,1};
    float opacity=1,fill=1,step=10;
    std::uint32_t color=0xffffffff;
    struct Half {
        float angle=0;
        gpg::Rect2f uv{0,0,1,1};
        draw::Point2 pivot{};
    } left,right;

    static void Refresh(Element&,ID3DDeviceResources*,SceneTextures*);          // 0xb254f0,0xb25600
    static bool Handle(Element&,const MauiEvent&,Element*&,const ActionSink&); // 0xb25620
    void SetValue(float);                                                        // 0xb25750
    // Caller selects the texture, or a solid sheet for the sector.
    void Draw(PrimitiveBatch&,gpg::Rect2i,bool textured);                          // 0xb24cf0
};

} // namespace Moho::ui
