#pragma once
#include "UIScene.h"
#include "D3DResources.h"
#include "QuadPrimitives.h"

namespace Moho::ui {
// BDF tables 12 and 13 share a row-major array of three or nine images.
// Texture paths live in Element::Style. Each instance retains its sheets.
struct SceneSlice {
    using Paths=std::array<std::string,9>;
    std::array<std::shared_ptr<ID3DTextureSheet>,9> sheets;                     // 0xb18480, 0xb18f60
    static unsigned Count(Kind kind) {
        return kind==Kind::Frame?3u:kind==Kind::Frame9?9u:0u;
    }
    void SetTextures(Element&,const Paths&,ID3DDeviceResources*,                 // 0xb189e0, 0xb19c80
                     SceneTextures* queue=nullptr);
    void Refresh(Element&,ID3DDeviceResources*,SceneTextures* queue=nullptr);    // 0xb18ec0, 0xb1aa50

    template<class Batch> unsigned Draw(Batch& batch,const Element& item) const {
        auto n=Count(item.kind);
        if (!n) return 0;
        for (unsigned i=0;i<n;++i) if (!sheets[i]) return 0;
        const float l=float(item.rect.x0),r=float(item.rect.x1);
        const float t=float(item.rect.y0),b=float(item.rect.y1);
        auto panel=[&](unsigned i,gpg::Rect2f rect) {
            batch.SetSheet(sheets[i]);
            draw::DrawClippedQuad(batch,rect,{0,0,1,1},rect,
                                  SceneTint(item.style.color,item.style.opacity));
        };
        // The ends keep their widths, including when the center inverts.
        auto tl=sheets[0]->GetSize();
        if (n==3) {                                                           // 0xb18700
            panel(0,{l,t,l+tl.x,b});
            auto right=r-sheets[2]->GetSize().x;
            panel(1,{l+tl.x,t,right,b});
            panel(2,{right,t,r,b});
            return n;
        }
        // 0xb19520 queries all nine sizes. The top edge actually uses
        // the top-right height. The center follows the four edge panels.
        panel(0,{l,t,l+tl.x,t+tl.y});
        auto tr=sheets[2]->GetSize();
        panel(2,{r-tr.x,t,r,t+tr.y});
        sheets[1]->GetSize();
        panel(1,{l+tl.x,t,r-tr.x,t+tr.y});
        auto bl=sheets[6]->GetSize();
        panel(6,{l,b-bl.y,l+bl.x,b});
        auto br=sheets[8]->GetSize();
        panel(8,{r-br.x,b-br.y,r,b});
        auto bottom=b-sheets[7]->GetSize().y;
        panel(7,{l+bl.x,bottom,r-br.x,b});
        auto left=l+sheets[3]->GetSize().x;
        panel(3,{l,t+tl.y,left,b-bl.y});
        auto right=r-sheets[5]->GetSize().x;
        panel(5,{right,t+tr.y,r,b-br.y});
        sheets[4]->GetSize();
        panel(4,{left,t+tr.y,right,bottom});
        return n;
    }
};
} // namespace Moho::ui
