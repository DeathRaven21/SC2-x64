#include "SelectionBox.h"
#include "BatchCache.h"
#include "GlyphRenderer.h"
#include "SelectionDragger.h"

namespace Moho {
void DrawSelectionBox(IGlyphRenderer& batch,const SelectionDragger2D& drag) {
    if (!drag.Dragging()) return;
    auto quad=[&](float l,float t,float r,float b) {
        constexpr unsigned white=0xffffffffu;
        batch.DrawQuad({{l,t,0},white,{0,0}},{{r,t,0},white,{0,1}},
                       {{r,b,0},white,{1,1}},{{l,b,0},white,{1,0}});
    };
    auto box=drag.Rectangle();
    auto& cache=BatchTextureCache::Get();
    batch.SetTexture(cache.Solid(DragSelectColor));
    quad(box.x0,box.y0,box.x1,box.y1);

    // Only the horizontal strips include the corners. This also keeps
    // the original winding for boxes less than two pixels high.
    batch.SetTexture(cache.Solid(0xa0ffffffu));
    quad(box.x0-1,box.y0-1,box.x1+1,box.y0+1);
    quad(box.x0-1,box.y1-1,box.x1+1,box.y1+1);
    quad(box.x0-1,box.y0+1,box.x0+1,box.y1-1);
    quad(box.x1-1,box.y0+1,box.x1+1,box.y1-1);
}
} // namespace Moho
