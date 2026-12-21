#include "HeightMap.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
int Dimension(int cells) {
    if (cells<1 || cells==std::numeric_limits<int>::max())
        throw std::invalid_argument("Invalid height map dimension");
    return cells+1;
}
std::size_t Offset(int x,int z,int width) {
    return std::size_t(z)*width+x;
}
} // namespace

HeightMap::HeightMap(int cellsX,int cellsZ)
    : width(Dimension(cellsX)),height(Dimension(cellsZ)),samples(std::size_t(width)*height) {
    unsigned span=std::max(cellsX,cellsZ)-1;
    int count=0;
    while (span) { ++count; span>>=1; }
    levels.resize(count);
    for (auto& level:levels) {
        cellsX=std::max(cellsX/2,1);
        cellsZ=std::max(cellsZ/2,1);
        level.width=cellsX;
        level.height=cellsZ;
        auto size=std::size_t(cellsX)*cellsZ;
        level.ranges.resize(size);
        level.errors.resize(size);
    }
}

std::uint16_t HeightMap::At(int x,int z) const {
    return samples[Offset(std::clamp(x,0,width-1),std::clamp(z,0,height-1),width)];
}

HeightRange HeightMap::Range(int x,int z,int lod) const {
    if (lod>0) {
        const auto& level=GetLevel(lod);
        return level.ranges[Offset(std::clamp(x,0,level.width-1),std::clamp(z,0,level.height-1),
                                   level.width)];
    }
    x=std::clamp(x,-1,width-1);
    z=std::clamp(z,-1,height-1);
    std::uint16_t a=At(x,z),b=At(x+1,z),c=At(x,z+1),d=At(x+1,z+1);
    return {std::min({a,b,c,d}),std::max({a,b,c,d})};
}

gpg::AxisAlignedBox HeightMap::Bounds(int x,int z,int lod) const {
    const auto range=Range(x,z,lod);
    auto shift=unsigned(lod)&31u;
    float size=float(int(1u<<shift));
    auto lowX=float(int(unsigned(x)<<shift)),lowZ=float(int(unsigned(z)<<shift));
    auto fitX=[&](float x) { return std::clamp(x,0.f,float(width-1)); };
    auto fitZ=[&](float z) { return std::clamp(z,0.f,float(height-1)); };
    return {{fitX(lowX),range.low*(1.f/128.f),fitZ(lowZ)},
            {fitX(lowX+size),range.high*(1.f/128.f),fitZ(lowZ+size)}};
}

gpg::Rect2i HeightMap::ClipCells(gpg::Rect2i r) const {
    return {std::max(0,r.x0),std::max(0,r.y0),std::min(width-1,r.x1),std::min(height-1,r.y1)};
}

void HeightMap::UpdateRanges(gpg::Rect2i cells) {
    auto r=ClipCells(cells);
    if (r.x0>=r.x1 || r.y0>=r.y1) return;
    const Level* prev=nullptr;
    for (auto& level:levels) {
        r={r.x0/2,r.y0/2,(r.x1+1)/2,(r.y1+1)/2};
        const int nx=prev ? prev->width : width;
        const int nz=prev ? prev->height : height;
        // The finest stored grid covers 2 x 2 cells, hence 3 x 3
        // samples. Each coarser grid combines four child ranges.
        const int side=prev ? 2 : 3;
        for (int z=r.y0;z<std::min(level.height,r.y1);++z) {
            for (int x=r.x0;x<std::min(level.width,r.x1);++x) {
                HeightRange range{65535,0};
                for (int row=2*z;row<std::min(2*z+side,nz);++row) {
                    for (int col=2*x;col<std::min(2*x+side,nx);++col) {
                        const auto i=Offset(col,row,nx);
                        auto child=prev ? prev->ranges[i] : HeightRange{samples[i],samples[i]};
                        range.low=std::min(range.low,child.low);
                        range.high=std::max(range.high,child.high);
                    }
                }
                level.ranges[Offset(x,z,level.width)]=range;
            }
        }
        prev=&level;
    }
}

void HeightMap::Fill(gpg::Rect2i rect,float value) {
    int x0=std::max(rect.x0,0),z0=std::max(rect.y0,0);
    // Both original edit paths cap X by the Z dimension. Also cap by
    // the allocated row width to keep tall rectangular maps in bounds.
    int x1=std::min({rect.x1,height,width}),z1=std::min(rect.y1,height);
    if (x0>=x1 || z0>=z1) return;
    float scaled=value*128.f;
    if (!(scaled<65535.f)) scaled=65535.f;
    if (scaled<0) scaled=0;
    for (int z=z0;z<z1;++z)
        std::fill_n(samples.data()+Offset(x0,z,width),x1-x0,std::uint16_t(scaled));
    UpdateRanges({x0-1,z0-1,x1,z1});
}

void HeightMap::Copy(gpg::Rect2i rect,const std::uint16_t* source,int stride) {
    int x0=std::max(rect.x0,0),z0=std::max(rect.y0,0);
    // Unlike Fill, the original copy loop includes the far vertices.
    int x1=std::min(rect.x1,height),z1=std::min(rect.y1,height);
    if (x0>=x1 || z0>=z1 || x0>=width || z0>=height) return;
    x1=std::min(x1,width-1);
    z1=std::min(z1,height-1);
    for (int z=z0;z<=z1;++z) {
        const auto* row=source+(std::ptrdiff_t(z)-rect.y0)*stride+(std::ptrdiff_t(x0)-rect.x0);
        for (int x=x0;x<=x1;++x) samples[Offset(x,z,width)]=row[x-x0];
    }
    UpdateRanges({x0-1,z0-1,x1,z1});
}
} // namespace Moho
