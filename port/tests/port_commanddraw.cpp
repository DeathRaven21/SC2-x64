#include "worldview_native.h"
#include "commanddraw_fixture.h"
#include "shape_batch.h"
#include "../src/moho/CommandGraphDraw.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/GlyphRenderer.h"

namespace worldselect {
struct Render : shapes::Session,IGlyphRenderer {
    std::shared_ptr<CD3DBatchTexture> icon=BatchTextureCache::Get().Solid(0xff000000);
    void SetTexture(const std::shared_ptr<CD3DBatchTexture>& t) override {
        if (!t) std::abort();
        Show(t==icon?1:2);
    }
    void DrawQuad(const TextureVertex& a,const TextureVertex& b,const TextureVertex& c,
                  const TextureVertex& d) override { PrimitiveBatch::DrawQuad(a,b,c,d); }
    void Result() {
        DrawResult(U(mVertices.size()),U(mIndices.size()),mVertices.data(),mIndices.data());
        mVertices.clear();
        mIndices.clear();
    }
};
struct HitDriver : Native {
    using Native::Native;
    void Hit(const HitPlan& p) {
        DrawPlan a(p.n);
        Render batch;
        CommandStyles styles;
        auto& s=styles[p.plan.types[0]];
        s.aspect=a.ratio;
        s.rate=a.rate;
        for (U i=0;i<3;++i) {
            s.lineColor[i]=a.line[i];s.glow[i]=a.power[i];
            s.nodeColor[i]=a.node[i];s.scale[i]=a.size[i];
        }
        if (a.texture) s.node=batch.icon;
        CommandWaypoint nodes[2];
        for (U i=0;i<2;++i) {
            std::memcpy(&nodes[i].position,a.position[i],12);
            nodes[i].weight=a.position[i][3];
            std::memcpy(&nodes[i].tangent,a.tangent[i],12);
        }
        auto& dest=nodes[1];
        dest.size=a.extent;
        if (a.live) dest.command.Set(commands[0]);
        commands[0]->AddUnit(3,units[a.member]);
        if (a.cursor<3) orders.cursorTarget.Set(units+a.cursor);
        CommandWaypointParams params;
        params.curveSegments=a.segments;
        params.curveSmoothness=a.smooth;
        params.lineScale=a.scale;
        CommandGraphDraw draw{orders,params,styles,a.hover,a.tick,a.fraction};
        CommandEdge edge;
        edge.source=a.from?nodes:nullptr;
        edge.dest=a.to?&dest:nullptr;
        edge.highlighted=a.highlighted;
        edge.width=a.width;
        gpg::Vector4 pixel{p.pixel[0],p.pixel[1],p.pixel[2],p.pixel[3]};
        Show(dest.Selected(orders));
        Show(unsigned(draw.Focus(dest)));
        draw.Line(batch,pixel,edge,a.glow);
        batch.Result();
        draw.Node(batch,pixel,dest);
        batch.Result();
        orders.cursorTarget.Set(nullptr);
    }
};
} // namespace worldselect

int main(int argc,char** argv) {
    bindtest::Entities host;
    bindtest::EntitiesSession catalog(worldselect::dispatchRecords);
    catalog.Publish();
    worldselect::HitCases<worldselect::HitDriver>(catalog.rules.get(),argc>1?std::atoi(argv[1]):512);
}
