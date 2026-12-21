#include "QuadPrimitives.h"
#include <cmath>

namespace Moho::draw {
namespace {
using Rect=gpg::Rect2f;
using Vec=gpg::Vector3;
using Color=std::uint32_t;

bool Intersect(Rect rect,Rect& clip) {
    if (rect.x0>clip.x0) clip.x0=rect.x0;
    if (!(rect.x1>clip.x1)) clip.x1=rect.x1;
    if (rect.y0>clip.y0) clip.y0=rect.y0;
    if (!(rect.y1>clip.y1)) clip.y1=rect.y1;
    return clip.x1>clip.x0 && clip.y1>clip.y0;
}

Rect Map(Rect rect,Rect from,Rect to) {
    auto x=[&](float t) { return (t-from.x0)/(from.x1-from.x0)*(to.x1-to.x0)+to.x0; };
    auto y=[&](float t) { return (t-from.y0)/(from.y1-from.y0)*(to.y1-to.y0)+to.y0; };
    return {x(rect.x0),y(rect.y0),x(rect.x1),y(rect.y1)};
}

bool Clip(Rect& rect,Rect& uv,Rect clip) {
    // Fully contained quads skip interpolation, including reversed UV bounds.
    if (clip.x0>rect.x0 || rect.x1>clip.x1 || clip.y0>rect.y0 || rect.y1>clip.y1) {
        if (!Intersect(rect,clip)) return false;
        uv=Map(clip,rect,uv);
        rect=clip;
    }
    return true;
}

struct Turn {
    Point2 pivot;
    float c,s;
    Turn(Point2 p,float angle):pivot(p),c(float(Cosine(angle))),s(float(Sine(angle))) {}
    Point2 operator()(Point2 point) const {
        auto d=point-pivot;
        return {c*d.x-s*d.y+pivot.x,c*d.y+s*d.x+pivot.y};
    }
};

void Quad(PrimitiveBatch& batch,Rect rect,Rect uv,Color color,const Turn* positions,const Turn* coords) {
    auto vertex=[&](Point2 p,Point2 t) {
        if (positions) p=(*positions)(p);
        if (coords) t=(*coords)(t);
        return TextureVertex{{p.x,p.y,0},color,{t.x,t.y}};
    };
    batch.DrawQuad(vertex({rect.x0,rect.y0},{uv.x0,uv.y0}),
                   vertex({rect.x1,rect.y0},{uv.x1,uv.y0}),
                   vertex({rect.x1,rect.y1},{uv.x1,uv.y1}),
                   vertex({rect.x0,rect.y1},{uv.x0,uv.y1}));
}
} // namespace

void DrawClippedQuad(PrimitiveBatch& batch,Rect rect,Rect uv,Rect clip,Color color) {
    if (Clip(rect,uv,clip)) Quad(batch,rect,uv,color,nullptr,nullptr);
}

void DrawTiledQuad(PrimitiveBatch& batch,Rect rect,Rect uv,Rect clip,Color color) {
    if (!Intersect(rect,clip)) return;
    const float x0=float(Floor(uv.x1>uv.x0 ? uv.x0 : uv.x1));
    const float y0=float(Floor(uv.y1>uv.y0 ? uv.y0 : uv.y1));
    const float x1=float(Ceil(uv.x1>uv.x0 ? uv.x1 : uv.x0));
    const float y1=float(Ceil(uv.y1>uv.y0 ? uv.y1 : uv.y0));
    if (!(std::isfinite(x0) && std::isfinite(x1) && std::isfinite(y0) && std::isfinite(y1))) return;
    // The original exits on equality. Stop if the next float cannot advance.
    for (float x=x0;x<x1;x+=1.f) {
        if (x+1.f==x) return;
        for (float y=y0;y<y1;y+=1.f) {
            if (y+1.f==y) return;
            Rect tile=Map({x,y,x+1.f,y+1.f},uv,rect);
            DrawClippedQuad(batch,tile,{0,0,1,1},clip,color);
        }
    }
}

void RotatePoint(Vec& point,Point2 pivot,float angle) {
    auto p=Turn(pivot,angle)({point.x,point.y});
    point={p.x,p.y,0};
}

void DrawRotatedQuad(PrimitiveBatch& batch,Rect rect,Rect uv,Rect clip,Color color,
                     Point2 pivot,float angle,Point2 uvPivot,float uvAngle) {
    if (!Clip(rect,uv,clip)) return;
    Turn positions(pivot,angle),coords(uvPivot,-uvAngle);
    Quad(batch,rect,uv,color,&positions,&coords);
}

void DrawRotatedQuad(PrimitiveBatch& batch,Rect rect,Rect uv,Rect clip,Color color,
                     Point2 pivot,float angle) {
    if (!Clip(rect,uv,clip)) return;
    Turn positions(pivot,angle);
    Quad(batch,rect,uv,color,&positions,nullptr);
}

void DrawQuadBorder(PrimitiveBatch& batch,Vec origin,Vec x,Vec y,Color color,float thickness,
                    const HeightField* terrain,float minHeight,float maxDifference) {
    // The first diagonal accumulates x,z,y. The second uses x,y,z.
    Vec a=y+x;
    double length=Sqrt(a.x*a.x+a.z*a.z+a.y*a.y);
    a=(length>0 ? a*(1.f/float(length)) : Vec{})*(thickness*.5f);
    Vec b=Unit(y-x)*(thickness*.5f);
    const Vec outer[]={origin-a,origin+x-b,origin+x+y+a,origin+y+b};
    const Vec inner[]={origin+a,origin+x+b,origin+x+y-a,origin+y-b};
    if (!terrain) {
        batch.DrawQuad(outer[0],outer[1],inner[1],inner[0],color);
        batch.DrawQuad(outer[1],outer[2],inner[2],inner[1],color);
        batch.DrawQuad(inner[3],inner[2],outer[2],outer[3],color);
        batch.DrawQuad(outer[0],inner[0],inner[3],outer[3],color);
        return;
    }
    auto project=[&](Vec p) {
        double h=terrain->Sample(p.x,p.z);
        p.y=(h<minHeight ? minHeight : float(h))+.1f;
        if (std::fabs(p.y-origin.y)>=maxDifference) p.y=origin.y;
        return p;
    };
    for (int i=0;i<4;++i) {
        int j=(i+1)&3;
        Vec p=project(outer[i]),q=project(inner[i]);
        Vec dp=(project(outer[j])-p)*.1f,dq=(project(inner[j])-q)*.1f;
        for (int k=0;k<10;++k) {
            Vec u=dp*float(k)+p,v=dq*float(k)+q;
            batch.DrawQuad(u,u+dp,v+dq,v,color);
        }
    }
}

void DrawEllipseBand(PrimitiveBatch& batch,Vec center,Vec outerX,Vec outerY,Vec innerX,Vec innerY,
                     Color color,unsigned segments,float sweep) {
    if (!segments) return;
    // On the first iteration the reciprocal is still in ST(0). Subsequent
    // iterations reload its single-precision copy from the stack.
    double fraction=1./segments;
    for (unsigned i=0;i<segments;++i) {
        double first=i*fraction*sweep,last=(i+1)*fraction*sweep;
        float c0=float(Cosine(first)),s0=float(Sine(first));
        float c1=float(Cosine(last)),s1=float(Sine(last));
        batch.DrawQuad(center+innerX*c0+innerY*s0,center+innerX*c1+innerY*s1,
                       center+outerX*c1+outerY*s1,center+outerX*c0+outerY*s0,color);
        fraction=float(fraction);
    }
}

void DrawCircleBand(PrimitiveBatch& batch,Vec center,Vec normal,float radius) {
    auto q=Rotation::Between({0,0,1},normal,{1,0,0});
    float outer=radius+.5f,inner=radius-.5f;
    DrawEllipseBand(batch,center,q.Rotate({outer,0,0}),q.Rotate({0,outer,0}),
                    q.Rotate({inner,0,0}),q.Rotate({0,inner,0}),0xff00d800,20,6.283185482025146484375f);
}

} // namespace Moho::draw
