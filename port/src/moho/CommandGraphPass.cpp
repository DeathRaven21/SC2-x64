#include "CommandGraphTarget.h"
#include "Camera.h"
#include "CommandGhost.h"
#include "D3DFont.h"
#include "HeightMap.h"
#include "PrimitiveBatch.h"
#include "STIMap.h"

namespace Moho {
float draw::CommandGraphTarget::Descent(const CD3DFont& font) const {
    return font.Metrics().descent;
}

void draw::CommandGraphTarget::Text(CD3DFont& font,const CommandLabel& label) {
    font.Draw(label.text.c_str(),Glyphs(),{label.x,label.y},~0u);
}

namespace {
gpg::Matrix4 LabelProjection(const draw::Camera& camera) {
    float x=camera.origin.x,y=camera.origin.y;
    float right=x+camera.size.x,bottom=y+camera.size.y;
    // The viewport has fractional edges. Only the half-pixel correction
    // uses the integer width and height of the destination.
    auto pixels=[](float value) {
        return value>=-0x1p31f && value<0x1p31f?float(int(value)):-0x1p31f;
    };
    float dx=(right+x)/(x-right)-1/pixels(camera.size.x);
    float dy=(bottom+y)/(bottom-y)+1/pixels(camera.size.y);
    return {{{2/(right-x),0,0,0},{0,2/(y-bottom),0,0},{0,0,-.5f,0},{dx,dy,.5f,1}}};
}
} // namespace

void UICommandGraph::Draw(draw::CommandGraphTarget& target,const draw::Camera& camera,
                          int animationTick,float fraction,unsigned currentTick,unsigned hoveredId) {
    CommandGraphDraw draw{mOrders,mParams,mStyles,hoveredId,animationTick,fraction};
    auto& batch=target.Queue();
    for (bool glow:{false,true}) {
        batch.Flush();
        target.Select(glow?"TCommandGlow":"TCommand");
        batch.SetTransforms(camera.matrices.view,camera.matrices.projection);
        for (const auto& [sheet,edges]:mLines) {
            target.Sheet(sheet);
            for (auto* edge:edges) draw.Line(batch,camera.pixel,*edge,glow);
        }
    }
    batch.Flush();
    target.Select("TAlphaBlendLinearSampleNoDepth");
    for (const auto& [id,node]:mWaypoints) draw.Node(target.Glyphs(),camera.pixel,node);

    batch.Flush();
    target.Select("TAlphaBlendLinearSample");
    target.White();
    for (auto& [id,node]:mWaypoints) {
        auto footprint=MoveCommandGhost(node,mOrders.entities,currentTick);
        if (footprint.unit && mServices.map) {
            auto terrain=mServices.map->Heights().View();
            draw::DrawBuildFootprint(batch,camera,*footprint.unit,footprint.position,footprint.color,
                                     &terrain,*mServices.map);
        }
    }

    batch.Flush();
    target.Select("TCommandOther");
    batch.SetProjection(LabelProjection(camera));
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});
    if (mFont) {
        auto* prefs=mServices.preferences?mServices.preferences:mOrders.view.lua;
        const float descent=target.Descent(*mFont);
        for (const auto& [id,node]:mWaypoints) {
            auto label=draw.Label(camera,node,currentTick,descent,prefs);
            if (!label.text.empty()) target.Text(*mFont,label);
        }
    }
    batch.Flush();
}
} // namespace Moho
