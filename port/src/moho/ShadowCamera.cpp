#include "ShadowCamera.h"
#include "ShadowFit.h"
#include "ShadowPlanes.h"
#include "DrawBox.h"
#include "DrawCull.h"
#include "ViewMatrix.h"
#include "gpg/MatrixInverse.h"
#include "gpg/MatrixMultiply.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <limits>

namespace Moho::draw::shadow {
namespace {
using gpg::Vector3;
using gpg::Matrix4;
using gpg::gal::MultiplyMatrices;
constexpr Vector3 corners[]={{-1,1,0},{1,1,0},{1,-1,0},{-1,-1,0},
                             {-1,1,1},{1,1,1},{1,-1,1},{-1,-1,1}};
constexpr Matrix4 identity{{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}};
constexpr float inf=std::numeric_limits<float>::infinity();

Matrix4 Slice(const Camera& camera,float nearZ,float farZ) {
    auto projection=camera.matrices.projection;
    projection.row[2][2]=farZ/(nearZ-farZ);
    projection.row[3][2]=farZ*nearZ/(farZ-nearZ);
    return MultiplyMatrices(camera.matrices.view,projection);
}

struct Extent {
    Vector3 low{FLT_MAX,FLT_MAX,FLT_MAX},high{-FLT_MAX,-FLT_MAX,-FLT_MAX};
    void Add(Vector3 p,float radius=0) {
        for (int i=0;i<3;++i) {
            low[i]=std::min(low[i],p[i]-radius);
            high[i]=std::max(high[i],p[i]+radius);
        }
    }
    Matrix4 Ortho(float nearZ,float farZ) const {
        float scale=1.f/(nearZ-farZ);
        return {{{2.f/(high.x-low.x),0,0,0},{0,2.f/(high.y-low.y),0,0},{0,0,scale,0},
                 {(low.x+high.x)/(low.x-high.x),(low.y+high.y)/(low.y-high.y),nearZ*scale,1}}};
    }
    Matrix4 Crop() const {
        float x0=std::max(-1.f,low.x),x1=std::min(1.f,high.x);
        float y0=std::max(-1.f,low.y),y1=std::min(1.f,high.y);
        if (x1==x0 || y1==y0) return identity;
        float a=1.f/(x1-x0),b=1.f/(y1-y0);
        return {{{2.f*a,0,0,0},{0,2.f*b,0,0},{0,0,1,0},
                 {((x0+x1)*.5f*a)*-2.f,((y0+y1)*.5f*b)*-2.f,0,1}}};
    }
};
} // namespace

Quality Quality::Select(int fidelity) {
    switch (fidelity) {
    case 1: return {1024,150,500,.1f,.28f};
    case 2: return {2048,200,550,.085f,.22f};
    case 3: return {4096,250,600,.07f,.16f};
    case 4: return {8192,300,700,.055f,.16f};
    default: return {4,0,0,0,0};
    }
}

void LightView::Set(const Camera& camera,Vector3 sun) {
    auto& r=camera.inverseView.row[2];
    Vector3 forward{-r[0],-r[1],-r[2]};
    Normalize(forward);
    Normalize(sun);
    direction=sun;
    facing=forward.y*sun.y+forward.z*sun.z+forward.x*sun.x;
    light=ViewMatrix(sun*10000.f,{},{0,1,0});
    Matrix4 inv{};
    if (!gpg::gal::InvertMatrix(light.row,inv.row)) {
        volume.Reset();
        return;
    }
    float minimum=FLT_MAX;
    Points projected;
    for (int i=0;i<8;++i) {
        auto p=ProjectPoint(light,ProjectPoint(camera.inverseViewProjection,corners[i]));
        projected[i]={p.x,p.y};
        minimum=std::min(p.z,minimum);
    }
    auto hull=Silhouette(projected);
    Planes planes;
    for (unsigned i=0;i<hull.count;++i) {
        auto point=[&](Point2 p) { return ProjectPoint(inv,{p.x,p.y,0}); };
        auto a=point(hull.points[i]),b=point(hull.points[(i+1)%hull.count]);
        auto normal=Cross(a-b,sun);
        InsertPlane(planes,planes.size(),{normal,normal.x*a.x+normal.z*a.z+normal.y*a.y});
    }
    auto end=ProjectPoint(inv,{0,0,minimum});
    auto axis=direction*(-1);
    InsertPlane(planes,planes.size(),{axis,axis.Dot(end)});
    SetVolume(volume,planes);
}

bool LightView::Fit(const Camera& camera,float depth,float distance,float maximum,const Settings& settings,
                    const std::vector<Caster>& objects,Projection& out) const {
    out.render=out.sample=out.ortho=out.compare=identity;
    out.indices.clear();
    if (volume.planes.size()==0 || camera.world.planes.size()<5 || settings.quality.size<8) return false;
    auto& nearPlane=camera.world.planes[4];
    auto shadow=direction*(-depth);
    Casters<Caster> candidates;
    candidates.reserve(objects.size());
    float nearest=inf,farthest=-inf;
    for (unsigned i=0;i<objects.size();++i) {
        auto& item=objects[i];
        auto p=item.box.center;
        if (!Visible(camera.world,gpg::Sphere{p,item.radius},shadow)) continue;
        float range=-(nearPlane.normal.DotReverse(p)-nearPlane.distance);
        nearest=std::min(nearest,range-item.radius);
        farthest=std::max(farthest,range+item.radius);
        AppendCaster(candidates,&item);
    }
    if (candidates.empty()) return false;

    auto& q=settings.quality;
    using Wide=long double;
    float span=settings.overrideDepth ? settings.depthOverride :
               float(q.nearSpan+(Wide(q.farSpan)-q.nearSpan)*(Wide(distance)/maximum));
    farthest=std::max(nearest,std::min(farthest,std::max(span,span+nearest)));
    // The caster bounds start at signed FLT_MAX (0xa0dd0f), even if
    // the depth cut rejects every object from the broad phase.
    Extent bounds;
    float minimum=inf,maximumZ=-inf;
    for (auto* candidate:candidates) {
        unsigned i=unsigned(candidate-objects.data());
        const auto& item=*candidate;
        auto p=item.box.center;
        auto radius=item.radius;
        float range=-(nearPlane.normal.Dot(p)-nearPlane.distance);
        if (range-radius>farthest || range+radius<nearest) continue;
        bounds.Add(ProjectPoint(light,p),radius);
        minimum=std::min(minimum,range-radius);
        maximumZ=std::max(maximumZ,range+radius);
        float scale=1.f-std::clamp((range-nearest)/farthest,0.f,1.f);
        float limit=-(nearPlane.normal.Dot(p-(direction*depth)*scale)-nearPlane.distance);
        minimum=std::min(minimum,limit-radius);
        maximumZ=std::max(maximumZ,limit+radius);
        out.indices.push_back(i);
    }

    float nearZ=-std::max(-ProjectPoint(camera.inverseProjection,{0,0,0}).z,
                          minimum-std::max(0.f,facing)*depth);
    float farZ=-maximumZ;
    Matrix4 slice=Slice(camera,nearZ,farZ);
    bool trapezoid=facing>=-.95f;
    Extent fit=bounds;
    if (trapezoid) {
        Matrix4 inv;
        // With no surviving caster the slice has no valid inverse.
        // 0xa0e277 discards the failure and still submits an empty pass.
        // Leave the initialized matrices intact in this case.
        if (!gpg::gal::InvertMatrix(slice.row,inv.row)) return out.indices.empty();
        fit=Extent{{inf,inf,inf},{-inf,-inf,-inf}};
        for (auto p:corners) fit.Add(ProjectPoint(light,ProjectPoint(inv,p)));
    }
    if (!out.indices.empty() && !(fit.high.x>fit.low.x && fit.high.y>fit.low.y)) return false;
    // The override is separate from its value. Zero still reaches the
    // original floating-point division and produces a nonfinite bias.
    float bias=float(std::fabs(Wide(bounds.high.z)-bounds.low.z)/span*q.slope+q.bias);
    out.ortho=MultiplyMatrices(light,fit.Ortho(-bounds.high.z,depth-bounds.low.z));
    out.compare=MultiplyMatrices(light,fit.Ortho(bias-bounds.high.z,bias-bounds.low.z+depth));
    auto warp=identity;
    if (trapezoid) {
        auto focus=Slice(camera,nearZ,nearZ+(farZ-nearZ)*.4f);
        auto& eye=camera.inverseView.row[3];
        warp=Warp(out.ortho,slice,focus,{eye[0],eye[1],eye[2]},-nearZ,q.size,settings.fitPercent);
    }
    out.render=MultiplyMatrices(out.ortho,warp);
    if (settings.clip) {
        Extent clip;
        for (auto i:out.indices)
            for (auto corner:Corners(objects[i].box)) clip.Add(ProjectPoint(out.render,corner));
        warp=MultiplyMatrices(warp,clip.Crop());
        out.render=MultiplyMatrices(out.ortho,warp);
    }
    out.sample=MultiplyMatrices(out.compare,warp);
    for (auto& row:out.sample.row) {
        row[0]=row[3]*.5f+row[0]*.5f;
        row[1]=row[3]*.5f+row[1]*-.5f;
    }
    return true;
}
} // namespace Moho::draw::shadow
