#include "DebugRender.h"
#include "BatchCache.h"
#include "D3DFont.h"
#include "PrimBatcher.h"

namespace Moho::draw {

gpg::Vector3 DebugCamera::Project(gpg::Vector3 p,float width,float height) const {
    auto component=[&](int i) {
        const auto& m=viewProjection.row;
        return p.z*m[2][i]+(p.y*m[1][i]+p.x*m[0][i])+m[3][i];
    };
    float w=component(3);
    float x=component(0)/w,y=component(1)/w;
    // X passes through a float temporary before floor. Y goes directly
    // from the x87 computation to the double argument.
    return {float(Floor(float((double(x)+1)*width*.5))),
            float(std::floor((double(y)+1)*-height*.5+height)),0};
}

void RenderDebugDraw(const DebugDraw& q,PrimBatcher& batch,const DebugCamera& camera,int w,int h) {
    RenderDebugDraw(q,batch,camera,w,h,
        [](std::uint32_t color) { return BatchTextureCache::Get().Solid(color); },
        [](int height,const char* face) { return CD3DFont::Get(height,face); });
}

} // namespace Moho::draw
