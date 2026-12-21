#include "HeightMap.h"
#include "BackgroundTask.h"
#include "DrawCull.h"
#include <algorithm>
#include <limits>

namespace Moho {
namespace {
using gpg::Vector3;
struct Facet {
    Vector3 normal;
    float distance;

    Facet(Vector3 origin,Vector3 a,Vector3 b) {
        normal=draw::Cross(a-origin,b-origin);
        auto& n=normal;
        double length=draw::Sqrt(n.x*n.x+n.z*n.z+n.y*n.y);
        if (length>1.e-6f) n*=1.f/float(length);
        else n={};
        distance=n.x*origin.x+n.z*origin.z+n.y*origin.y;
    }

    float Error(Vector3 p) const { return std::fabs(p.Dot(normal)-distance); }
};
} // namespace

void HeightMap::UpdateErrors(gpg::Rect2i r) {
    CBackgroundTaskControl control;
    ComputeErrors(control,ClipCells(r));
}

void HeightMap::UpdateRowErrors(int x0,int z,int x1) {
    CBackgroundTaskControl control;
    ComputeErrors(control,ClipCells({x0,z,x1,z}));
}

void HeightMap::UpdateErrors(CBackgroundTaskControl& control,gpg::Rect2i r) {
    ComputeErrors(control,ClipCells(r));
}

void HeightMap::ComputeErrors(CBackgroundTaskControl& control,gpg::Rect2i r) {
    auto point=[&](int x,int z) {
        return Vector3{float(x),At(x,z)*(1.f/128.f),float(z)};
    };
    const Level* prev=nullptr;
    std::int64_t stride=1;
    for (auto& level:levels) {
        stride*=2;
        r={r.x0/2,r.y0/2,(r.x1+1)/2,(r.y1+1)/2};
        for (int z=r.y0;z<std::min(r.y1,level.height);++z) {
            control.Checkpoint();
            int z0=int(std::min<std::int64_t>(z*stride,height-1));
            int z1=int(std::min<std::int64_t>((z+1)*stride,height-1));
            if (z0==z1) continue;
            for (int x=r.x0;x<std::min(r.x1,level.width);++x) {
                int x0=int(std::min<std::int64_t>(x*stride,width-1));
                int x1=int(std::min<std::int64_t>((x+1)*stride,width-1));
                auto p=point(x0,z0),q=point(x1,z1);
                Facet right(p,point(x1,z0),q),left(p,q,point(x0,z1));
                float error=0;
                for (int row=z0;row<=z1;++row) {
                    int offset=int(std::int64_t(row-z0)*(x1-x0)/(z1-z0));
                    // The original first loop ends at the relative
                    // offset, and only the second adds the cell origin.
                    for (int col=x0;col<=offset;++col)
                        error=std::max(error,left.Error(point(col,row)));
                    for (int col=x0+offset;col<=x1;++col)
                        error=std::max(error,right.Error(point(col,row)));
                }
                auto value=std::uint16_t(std::clamp(error*128.f,0.f,65535.f));
                if (prev) {
                    for (int row=2*z;row<std::min(2*z+2,prev->height);++row)
                        for (int col=2*x;col<std::min(2*x+2,prev->width);++col)
                            value=std::max(value,prev->errors[std::size_t(row)*prev->width+col]);
                }
                level.errors[std::size_t(z)*level.width+x]=value;
            }
        }
        prev=&level;
    }
}

void HeightMap::AddVisible(const draw::Frustum& f,int x,int z,int lod,
                           std::uint32_t mask,gpg::AxisAlignedBox& bounds) const {
    if ((std::uint64_t(x)<<lod)>=unsigned(width-1) ||
        (std::uint64_t(z)<<lod)>=unsigned(height-1)) return;
    auto box=Bounds(x,z,lod);
    if (!draw::Cull(f,box,mask)) return;
    if (!lod || !mask) {
        for (int i=0;i<3;++i) {
            if (!(box.low[i]>bounds.low[i])) bounds.low[i]=box.low[i];
            if (box.high[i]>bounds.high[i]) bounds.high[i]=box.high[i];
        }
        return;
    }
    bool contained=true;
    for (int i=0;i<3;++i)
        if (box.low[i]<bounds.low[i] || box.high[i]>bounds.high[i]) contained=false;
    if (contained) return;
    for (int row=2*z;row<=2*z+1;++row)
        for (int col=2*x;col<=2*x+1;++col)
            AddVisible(f,col,row,lod-1,mask,bounds);
}

gpg::AxisAlignedBox HeightMap::VisibleBounds(const draw::Frustum& f) const {
    constexpr float m=std::numeric_limits<float>::max();
    gpg::AxisAlignedBox result{{m,m,m},{-m,-m,-m}};
    auto mask=(1u<<(f.planes.size()&31u))-1u;
    AddVisible(f,0,0,LevelCount(),mask,result);
    return result;
}

} // namespace Moho
