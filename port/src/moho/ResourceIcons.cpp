#include "ResourceIcons.h"
#include "Camera.h"
#include "DebugDraw.h"
#include "PrimitiveBatch.h"
#include "SimResources.h"
#include <cmath>

namespace Moho::draw {

unsigned DrawResourceIcons(ResourceIconTarget& target,const Camera& camera,const IResources& resources,
                           const HeightField& field,gpg::Rect2i area,float elapsed,
                           const ResourceIconSettings& settings) {
    if (!settings.enabled) return 0;
    target.Select("TResourceIcon");
    auto& batch=target.Queue();
    const float w=float(int(camera.size.x)),h=float(int(camera.size.y));
    batch.SetProjection({{{2/w,0,0,0},{0,2/-h,0,0},{0,0,-.5f,0},
                          {-1-1/w,1+1/h,.5f,1}}});
    batch.SetView({{{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}}});

    gpg::fastvector_n<Point2,64> mass;
    gpg::fastvector_n<Point2,16> hydro;
    gpg::fastvector_n<ResourceDeposit,64> visible;
    resources.AppendVisible(camera.world,field,visible);
    for (auto& deposit:visible) {
        auto r=deposit.area;
        if (r.x0<area.x0 || r.x1>area.x1 || r.y0<area.y0 || r.y1>area.y1) continue;
        float x=float(r.x1-r.x0)*.5f+float(r.x0);
        float z=float(r.y1-r.y0)*.5f+float(r.y0);
        float y=float(field.Sample(x,z));
        const auto& s=camera.scaled;
        if (!(x*s.x+y*s.y+z*s.z+s.w>settings.distance)) continue;
        auto v=ProjectPoint(camera.matrices.viewProjection,{x,y,z});
        // The x87 path rounds screen Y to float before floor, X to double.
        double px=(double(v.x)+1)*camera.size.x*.5;
        float py=float(camera.size.y+(double(v.y)+1)*-camera.size.y*.5);
        Point2 p{float(std::floor(px)),std::floor(py)};
        if (deposit.type==RESTYPE_Mass) mass.InsertRange(mass.end(),&p,&p+1);
        else hydro.InsertRange(hydro.end(),&p,&p+1);
    }

    unsigned count=0;
    auto draw=[&](const char* path,const gpg::fastvector<Point2>& positions) {
        unsigned width=0,height=0;
        if (!target.Bind(path,1,width,height)) return;
        const float dx=float(width>>2)*settings.scale,dy=float(height>>2)*settings.scale;
        for (auto p:positions) {
            batch.DrawQuad({p.x-dx,p.y-dy,0},{p.x-dx,p.y+dy,0},
                           {p.x+dx,p.y+dy,0},{p.x+dx,p.y-dy,0},0xffffffffu);
            ++count;
        }
    };
    draw("/textures/splats/mass_strategic.dds",mass);
    draw("/textures/splats/hydrocarbon_strategic.dds",hydro);
    target.SetTime(elapsed);
    batch.Flush();
    return count;
}
} // namespace Moho::draw
