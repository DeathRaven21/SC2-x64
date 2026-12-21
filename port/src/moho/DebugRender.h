#pragma once
#include "DebugDraw.h"
#include "TextureVertex.h"
#include <limits>

namespace Moho {
class PrimBatcher;

namespace draw {

// Three consecutive matrices at camera offsets +0x1c, +0x5c and +0x9c.
struct DebugCamera {
    gpg::Matrix4 projection,view,viewProjection;
    gpg::Vector3 Project(gpg::Vector3,float width,float height) const;
};

void RenderDebugDraw(const DebugDraw&,PrimBatcher&,const DebugCamera&,int width,int height);

// 0x457220. Geometry is consumed synchronously. The two factories provide
// solid batch textures and counted fonts from the renderer's caches.
template<class Batch,class Solid,class GetFont>
void RenderDebugDraw(const DebugDraw& q,Batch& batch,const DebugCamera& camera,
                     int width,int height,Solid solid,GetFont getFont) {
    constexpr auto limit=std::numeric_limits<float>::quiet_NaN();
    batch.Select("TAlphaBlendLinearSampleNoDepth");
    batch.SetProjection(camera.projection);
    batch.SetView(camera.view);
    batch.SetTexture(solid(~0u));
    for (const auto& line:q.lines)
        batch.DrawLine({line.start,line.first,{0,0}},{line.end,line.last,{1,0}});
    for (const auto& label:q.worldText) {
        auto font=getFont(label.height,"Arial");
        if (font)
            font->Draw(label.text.c_str(),batch,label.origin,label.x,label.y,label.color,limit);
    }
    for (const auto& quad:q.quads) {
        batch.SetTexture(solid(quad.color));
        auto& v=quad.corners;
        batch.DrawQuad({v[0],~0u,{0,1}},{v[1],~0u,{1,1}},{v[2],~0u,{1,0}},{v[3],~0u,{0,0}});
    }

    float w=float(width),h=float(height);
    batch.SetProjection({{{2.f/w,0,0,0},{0,2.f/-h,0,0},{0,0,-.5f,0},
                          {w/-w-1.f/w,h/h+1.f/h,.5f,1}}});
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});

    int lastHeight=-1;
    decltype(getFont(0,"Arial")) font{};
    auto draw=[&](const auto& label,gpg::Vector3 origin) {
        if (lastHeight!=label.height) {
            font=getFont(label.height,"Arial");
            lastHeight=label.height;
        }
        if (!font) return;
        gpg::Vector3 x{1,0,0},y{0,-1,0};
        font->Draw(label.text.c_str(),batch,{origin.x+1,origin.y+1,0},x,y,0xff000000,limit);
        font->Draw(label.text.c_str(),batch,origin,x,y,label.color,limit);
    };
    for (const auto& label:q.labels) draw(label,camera.Project(label.origin,w,h));
    for (const auto& label:q.screenText) draw(label,{label.origin.x,label.origin.y,0});
    batch.Flush();
}
} // namespace draw
} // namespace Moho
