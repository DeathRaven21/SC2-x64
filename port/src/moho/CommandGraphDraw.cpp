#include "CommandGraphDraw.h"
#include "BatchCache.h"
#include "CommandCurve.h"
#include "DrawMath.h"
#include "GlyphRenderer.h"
#include <algorithm>
#include <cmath>

namespace Moho {
namespace {
using Vec=gpg::Vector3;
unsigned Index(CommandFocus state) {
    return state==CommandFocus::Normal?0:state==CommandFocus::Selected?1:2;
}
float PixelScale(const gpg::Vector4& pixel,Vec p) {
    return ((pixel.y*p.y+pixel.z*p.z)+pixel.x*p.x)+pixel.w;
}
Vec Tangent(Vec value,Vec fallback) {
    return value.Dot(value)!=0.f?value:fallback;
}
unsigned GlowMask(float glow) {
    float value=glow*255.f;
    if (!(value>=-2147483648.f && value<2147483648.f)) return 0;
    return unsigned(int(value))<<24;
}
} // namespace

CommandFocus CommandGraphDraw::Focus(const CommandWaypoint& node) const {
    auto* command=node.command.Get();
    if (!command) return CommandFocus::Normal;
    if (auto* unit=dynamic_cast<UserUnit*>(orders.cursorTarget.Get())) {
        if (command->Members(orders.entities).count(unit)) return CommandFocus::Highlighted;
    }
    if (unsigned(command->mConstant.mId)==hoveredId) return CommandFocus::Highlighted;
    return node.Selected(orders)?CommandFocus::Selected:CommandFocus::Normal;
}

void CommandGraphDraw::Line(PrimitiveBatch& batch,const gpg::Vector4& pixel,
                            const CommandEdge& edge,bool glow) const {
    auto *a=edge.source,*b=edge.dest;
    auto* command=b?b->command.Get():nullptr;
    if (!a || !command) return;
    Vec start=a->Position(),end=b->Position();
    float w=std::max(2.f*PixelScale(pixel,start),2.f*PixelScale(pixel,end));
    w=(edge.width+w)*params.lineScale;
    Vec difference=end-start,direction=draw::Unit(difference);
    Vec from=Tangent(a->tangent,direction),to=Tangent(b->tangent,direction);
    const float distance=float(.25*draw::Sqrt((difference.z*difference.z+
                                difference.y*difference.y)+difference.x*difference.x));
    const float k=std::min(params.curveSmoothness*w,distance);
    const auto type=unsigned(command->Type());
    if (type>=styles.size()) return;
    const auto& style=styles[type];
    unsigned index=Index(edge.highlighted?CommandFocus::Highlighted:Focus(*b));
    unsigned color=style.lineColor[index];
    if (glow) color&=GlowMask(style.glow[index]);
    float u=float(1.-std::fmod((double(tick)+fraction)*style.rate,1.));
    CommandCurve curve{start,end,from*k,to*k};
    curve.Draw(batch,params.curveSegments,w,color,u,style.aspect);
}

void CommandGraphDraw::Node(IGlyphRenderer& batch,const gpg::Vector4& pixel,
                            const CommandWaypoint& node) const {
    auto* command=node.command.Get();
    if (!command) return;
    const auto type=unsigned(command->Type());
    if (type>=styles.size()) return;
    const auto& style=styles[type];
    auto texture=style.node;
    auto state=Focus(node);
    if (!texture && state==CommandFocus::Highlighted)
        texture=BatchTextureCache::Get().Solid(0xff30f030);
    if (!texture) return;
    const unsigned index=Index(state),color=style.nodeColor[index];
    auto p=node.Position();
    const float unit=PixelScale(pixel,p);
    float size=style.scale[index]*node.size/unit;
    size=std::max(params.minSize,std::min(params.maxSize,size))*unit;
    batch.SetTexture(texture);
    batch.DrawQuad({{p.x-size,p.y,p.z+size},color,{0,1}},{{p.x-size,p.y,p.z-size},color,{0,0}},
                   {{p.x+size,p.y,p.z-size},color,{1,0}},{{p.x+size,p.y,p.z+size},color,{1,1}});
}
} // namespace Moho
