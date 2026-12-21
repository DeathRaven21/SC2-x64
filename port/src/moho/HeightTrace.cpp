#include "HeightMap.h"
#include "HeightPlane.h"
#include "BoundsReflect.h"
#include "Frustum.h"
#include "GridLine.h"
#include <algorithm>

namespace Moho {
using gpg::Vector3;
namespace draw {
Vector3 UnitCross(Vector3 a,Vector3 b) {
    auto n=Cross(a,b);
    Normalize(n);
    return n;
}

gpg::Plane PlaneThrough(Vector3 p,Vector3 a,Vector3 b) {
    auto n=UnitCross(a-p,b-p);
    return {n,p.z*n.z+p.x*n.x+p.y*n.y};
}
} // namespace draw

namespace {
bool ClipAxis(float p,float d,float span,float& first,float& last) {
    if (d==0.f) return !(p<0.f || p>span);
    float t0=(-1.f/d)*p,t1=(span-p)/d;
    if (!(t1>t0)) std::swap(t0,t1);
    if (t0>first) first=t0;
    if (!(t1>last)) last=t1;
    return true;
}

int InitialLevel(float distance,int levels) {
    auto n=static_cast<unsigned>(RoundToInt(std::ceil(distance)));
    int level=0;
    while (n>1 && level<levels) {
        n>>=1;
        ++level;
    }
    return level;
}

float DotZYX(Vector3 a,Vector3 b) { return a.z*b.z+a.y*b.y+a.x*b.x; }

// 0x49f740 and 0x49f9d0 split the cell along the increasing diagonal.
// The first test uses the lower-X triangle, the second the upper-X one.
bool TraceCell(const draw::HeightField& field,int x,int z,const draw::Ray& ray,
               float first,float last,float& time) {
    auto vertex=[&](int x,int z) {
        auto y=field.data[std::size_t(z)*field.width+x];
        return Vector3{float(x),y*(1.f/128.f),float(z)};
    };
    auto p=ray.origin,d=ray.direction;
    auto test=[&](bool left,Vector3 a,Vector3 b) {
        auto start=vertex(x,z),end=vertex(x+1,z+1);
        auto plane=left ? draw::PlaneThrough(start,vertex(x,z+1),end)
                        : draw::PlaneThrough(start,end,vertex(x+1,z));
        auto n=plane.normal;
        if (DotZYX(a,n)-plane.distance<0.f) {
            time=first;
            return true;
        }
        if (DotZYX(b,n)-plane.distance<0.f) {
            time=-((DotZYX(p,n)-plane.distance)/DotZYX(d,n));
            return true;
        }
        return false;
    };
    const auto a=p+d*first,b=p+d*last;
    float diagonal=float(x-z);
    bool left=diagonal>a.x-a.z;
    if (left==(diagonal>b.x-b.z)) return test(left,a,b);
    float t=(diagonal-(p.x-p.z))/(d.x-d.z);
    auto at=p+d*t;
    return test(left,a,at) || test(!left,at,b);
}
} // namespace

bool HeightMap::Clip(const draw::Ray& ray,float& first,float& last) const {
    const auto p=ray.origin,d=ray.direction;
    float a=first,b=last;
    if (!ClipAxis(p.x,d.x,float(width-1),a,b) ||
        !ClipAxis(p.z,d.z,float(height-1),a,b)) return false;
    if (d.y!=0.f) {
        const auto high=Range(0,0,LevelCount()).high;
        const float t=(high*(1.f/128.f)-p.y)/d.y;
        if (d.y<0.f) {
            if (t>a) a=t;
        } else if (!(t>b)) b=t;
    }
    first=a;
    last=b;
    return b>=a;
}

bool HeightMap::Trace(const draw::Ray& ray,float& time) const {
    auto p=ray.origin,d=ray.direction;
    float first=ray.minimum,last=ray.maximum;
    if (!Clip(ray,first,last)) return false;
    if (d.x==0.f && d.z==0.f) {
        float t=(float(View().Sample(p.x,p.z))-p.y)/d.y;
        if (!(t>=first && t<=last)) return false;
        time=t;
        return true;
    }
    float span=(last-first)*std::max(std::fabs(d.x),std::fabs(d.z))*2.f;
    int level=InitialLevel(span,LevelCount());
    auto from=p+d*first,to=p+d*last;
    if (!std::isfinite(from.x) || !std::isfinite(from.z) ||
        !std::isfinite(to.x) || !std::isfinite(to.z)) return false;
    GridLine line(from.x,from.z,to.x,to.z,1<<level);
    for (;;) {
        int x=line.cellX^line.maskX,z=line.cellY^line.maskY;
        int size=line.cellSize;
        auto stepX=[&](int delta) {
            return (float(line.cellY+delta)-line.y1)*line.dx >
                   (float(line.cellX+delta)-line.x1)*line.dy;
        };
        if (stepX(size)) line.cellX+=size;
        else line.cellY+=size;

        bool finished=float(line.cellX)>line.x1 || float(line.cellY)>line.y1;
        float end=last;
        if (!finished) {
            int nextX=line.cellX^line.maskX,nextZ=line.cellY^line.maskY;
            end=x==nextX ? (float(std::max(z,nextZ))-p.z)/d.z
                         : (float(std::max(x,nextX))-p.x)/d.x;
        }
        if (x>=0 && x<width-1 && z>=0 && z<height-1) {
            if (level>0) {
                float high=Range(x>>level,z>>level,level).high*(1.f/128.f);
                if (p.y+d.y*first<=high || p.y+d.y*end<=high) {
                    // Back up across the last grid boundary, then use
                    // GridLine's tie rules to select the finer child.
                    if (stepX(0)) line.cellY-=size;
                    else line.cellX-=size;
                    line.SetCellSize(1<<--level);
                    continue;
                }
            } else if (TraceCell(View(),x,z,ray,first,end,time)) return true;
        }
        if (finished) return false;
        first=end;
    }
}

Vector3 HeightMap::Intersect(const draw::Ray& ray,draw::Point2* times) const {
    float t;
    if (!Trace(ray,t)) return InvalidVector3f();
    if (times) times->x=t;
    return ray.origin+ray.direction*t;
}
} // namespace Moho
