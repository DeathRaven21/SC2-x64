#pragma once
#include "UIScene.h"
#include "QuadPrimitives.h"

namespace Moho::ui {
struct SceneSlider {
    std::shared_ptr<ID3DTextureSheet> track,thumb;
    int step=1,state=0,index=0,axis=0;
    bool pressed=false;

    void Initialize(Element&,ID3DDeviceResources*);                             // 0xb24240
    void Refresh(Element&,ID3DDeviceResources*);                                // 0xb246d0
    void SetState(Element&,int,ID3DDeviceResources*);                           // 0xb24910
    gpg::Rect2i HandleRect(const Element&) const;                               // 0xb24930
    int Maximum(const Element&) const;                                          // 0xb249e0
    bool Handle(Element&,const MauiEvent&,Element*&,ID3DDeviceResources*);     // 0xb24710

    template<class Batch> void Draw(Batch& batch,const Element& item) const {   // 0xb242e0
        auto panel=[&](const auto& sheet,gpg::Rect2i bounds) {
            batch.SetSheet(sheet);
            gpg::Rect2f r{float(bounds.x0),float(bounds.y0),float(bounds.x1),float(bounds.y1)};
            draw::DrawClippedQuad(batch,r,{0,0,1,1},r,SceneTint(item.style.color,item.style.opacity));
        };
        if (track) panel(track,item.rect);
        if (thumb) panel(thumb,HandleRect(item));
    }
};
} // namespace Moho::ui