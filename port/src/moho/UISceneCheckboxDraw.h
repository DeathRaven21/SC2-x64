#pragma once
#include "UIScene.h"
#include "QuadPrimitives.h"

namespace Moho::ui {
// 0xb0fcb0 and 0xb10b90. Opacity supplies the entire alpha byte. The packed tint
// contributes only the three color channels.
template<class Batch>
void DrawButtonQuad(Batch& batch,const Element& item,const std::shared_ptr<ID3DTextureSheet>& sheet) {
    if (!sheet) return;
    auto& s=item.style;
    batch.SetSheet(sheet);
    gpg::Rect2f r{float(item.rect.x0),float(item.rect.y0),
                  float(item.rect.x1),float(item.rect.y1)};
    double product=double(s.opacity)*-255;
    unsigned alpha=product>=-0x1p63 && product<0x1p63?unsigned(std::int64_t(product)):0;
    unsigned color=(s.color&0xffffffu)-(alpha<<24);
    if (item.rotation!=0) {
        draw::Point2 center{r.x0+(r.x1-r.x0)*.5f,r.y0+(r.y1-r.y0)*.5f};
        draw::DrawRotatedQuad(batch,r,s.uv,r,color,s.image.hasPivot?s.image.pivot:center,item.rotation);
    } else draw::DrawClippedQuad(batch,r,s.uv,r,color);
}
template<class Batch>
void DrawCheckbox(Batch& batch,const Element& item,const std::shared_ptr<ID3DTextureSheet>& sheet) {
    DrawButtonQuad(batch,item,sheet);
}
} // namespace Moho::ui