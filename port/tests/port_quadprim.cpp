#include "shape_batch.h"
#include "../src/moho/QuadPrimitives.h"
namespace shapes {
using Rect=gpg::Rect2f;
using Point=Moho::draw::Point2;
}
#include "quadprim_fixture.h"

namespace shapes {
using namespace Moho::draw;

void Test(Session& batch,const Case& t) {
    auto point=t.origin;
    RotatePoint(point,t.pivot,t.angle);
    floats::Print(point);
    DrawClippedQuad(batch,t.rect,t.uv,t.clip,t.color);
    DrawRotatedQuad(batch,t.rect,t.uv,t.clip,t.color,t.pivot,t.angle,t.uvPivot,t.uvAngle);
    DrawRotatedQuad(batch,t.rect,t.uv,t.clip,t.color,t.pivot,t.angle);
    batch.Flush();
    DrawTiledQuad(batch,t.rect,t.uv,t.clip,t.color);
    batch.Flush();
    HeightField terrain{t.heights,12,7};
    DrawQuadBorder(batch,t.origin,t.x,t.y,t.color,t.thickness,nullptr,t.minHeight,t.maxDifference);
    batch.Flush();
    DrawQuadBorder(batch,t.origin,t.x,t.y,t.color,t.thickness,&terrain,t.minHeight,t.maxDifference);
    batch.Flush();
    DrawEllipseBand(batch,t.origin,t.x,t.y,t.u,t.v,t.color,t.segments,t.sweep);
    batch.Flush();
    DrawCircleBand(batch,t.origin,t.u,t.thickness);
}
}
int main(int argc,char** argv) { return shapes::Run(argc,argv); }
