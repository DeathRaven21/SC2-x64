#pragma once
#include "UISceneScrollBar.h"
#include "TextureVertex.h"
#include "D3DResources.h"
#include <cmath>

namespace Moho::ui {
// 0xb22a60. The horizontal control rotates the UVs and uses the same
// vertical cap measurements as the vertical control.
template<class Batch>
void DrawScrollBar(Batch& batch,const Element& item,const SceneScrollBar& bar) {
    auto span=bar.Measure(item.rect,bar.GetRange());
    float first=std::floor(span.first),last=std::floor(span.last);
    const float x=float(item.rect.x0),right=float(item.rect.x1);
    const float y=float(item.rect.y0),bottom=float(item.rect.y1);
    const unsigned color=SceneTint(item.style.color,item.style.opacity);
    auto vertex=[&](float px,float py,float u,float v) {
        return TextureVertex{{px,py,0},color,bar.axis?TextureUV{v,1-u}:TextureUV{u,v}};
    };
    auto panel=[&](const auto& sheet,float left,float top,float r,float b) {
        batch.SetSheet(sheet);
        batch.DrawQuad(vertex(left,top,0,0),vertex(r,top,1,0),
                       vertex(r,b,1,1),vertex(left,b,0,1));
    };
    if (bar.track) panel(bar.track,x,y,right,bottom);
    if (!bar.start || !bar.end || !bar.middle) return;
    const float tail=bar.end->GetSize().y;
    const float head=bar.start->GetSize().y;
    const float length=head+tail;
    if (length>=last-first) {
        const float center=last-(last-first)*.5f;
        first=center-head;
        last=center+tail;
    }
    if (!bar.axis) {
        panel(bar.start,x,first,right,first+head);
        panel(bar.end,x,last-tail,right,last);
        if (length<std::abs(last-first))
            panel(bar.middle,x,(first+head)-1.f,right,last-tail);
    } else {
        panel(bar.start,first-head,y,first,bottom);
        panel(bar.end,last,y,tail+last,bottom);
        if (length<std::abs(last-first))
            panel(bar.middle,tail+last,y,first-head,bottom);
    }
}
} // namespace Moho::ui