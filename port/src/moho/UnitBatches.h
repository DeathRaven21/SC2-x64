#pragma once
#include "gpg/GraphicsContext.h"
#include <algorithm>

namespace Moho::draw {

// 0x9edf10. Matrix registers restart at the first slot for every batch. Offsets
// on the instance streams, in contrast, are relative to the whole upload.
template<class Render,class SetMatrices,class Buffer,class Matrix>
void DrawUnitBatches(Render& renderer,SetMatrices matrices,const Buffer& vertices,
                     const Buffer& instances,const Buffer& uv,const Matrix* palette,
                     unsigned count,unsigned perBatch,unsigned bones,unsigned totalIndices,
                     unsigned firstIndex,unsigned indices,unsigned firstVertex,unsigned vertexCount) {
    if (!count || !perBatch) return;
    gpg::gal::DrawIndexedContext draw(4,firstVertex,vertexCount,indices?indices:totalIndices,firstIndex,0);
    for (unsigned first=0;first<count;) {
        auto size=std::min(count-first,perBatch);
        matrices(palette+first*bones,3*size*bones);
        renderer.SetVertexBuffer(0,vertices,size,0);
        renderer.SetVertexBuffer(1,instances,1,first);
        if (uv) renderer.SetVertexBuffer(2,uv,1,first);
        renderer.DrawIndexed(draw);
        first+=size;
    }
}
} // namespace Moho::draw