#pragma once
#include "UIScene.h"
#include "QuadPrimitives.h"

namespace Moho::ui {
// 0xb17b70. The sheet can be held by the control or by ScenePainter's
// cache for packed controls. A custom renderer runs after the sheet pass.
template<class Batch>
void DrawImage(Batch& batch,const Element& item,const std::shared_ptr<ID3DTextureSheet>& sheet,
               const std::function<void(const Element&,Batch&)>& custom={}) {
    if (sheet) {
        auto& s=item.style;
        auto& image=s.image;
        batch.SetSheet(sheet);
        gpg::Rect2f r{float(item.rect.x0),float(item.rect.y0),
                      float(item.rect.x1),float(item.rect.y1)};
        if (image.tiled) batch.Select("TAlphaBlendLinearSampleNoDepthWrap");
        // The x87 code truncates the opacity product to 64 bits, then
        // takes the low byte of that result without saturating it.
        double product=double(s.color>>24)*s.opacity;
        unsigned alpha=product>=-0x1p63 && product<0x1p63 ? unsigned(std::int64_t(product)):0;
        unsigned color=(s.color&0xffffffu)|(alpha<<24);
        auto center=[](const gpg::Rect2f& rect) {
            return draw::Point2{rect.x0+(rect.x1-rect.x0)*.5f,
                                rect.y0+(rect.y1-rect.y0)*.5f};
        };
        if (image.uvAngle!=0)
            draw::DrawRotatedQuad(batch,r,s.uv,r,color,
                                  image.hasPivot?image.pivot:center(r),item.rotation,
                                  image.hasUVPivot?image.uvPivot:center(s.uv),image.uvAngle);
        else if (item.rotation!=0)
            draw::DrawRotatedQuad(batch,r,s.uv,r,color,
                                  image.hasPivot?image.pivot:center(r),item.rotation);
        else draw::DrawClippedQuad(batch,r,s.uv,r,color);
        if (image.tiled) {
            batch.Flush();
            batch.Select("TAlphaBlendLinearSampleNoDepth");
        }
    }
    if (custom) {
        batch.Flush();
        custom(item,batch);
    }
}
} // namespace Moho::ui