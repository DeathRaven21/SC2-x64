#include "PathObstacles.h"
#include <cstring>
#include <utility>

namespace Moho {
namespace {
unsigned Packed(SOCellPos p) {
    return std::uint16_t(p.x) | (unsigned(std::uint16_t(p.z))<<16);
}
std::uint8_t* Row(PathObstacles::Layer layer,SOCellPos p,unsigned row) {
    // 0xb54d80..0xb54e90 take local coordinates directly.
    return layer.bytes+(std::size_t(p.z)+row)*layer.width+p.x;
}
} // namespace

PathObstacles::PathObstacles(std::vector<Layer> layers,PathObstacleEvents* events)
    : mLayers(std::move(layers)),mEvents(events) {}

bool PathObstacles::Add(SOCellPos p,int dx,int dz,const std::vector<std::uint8_t>& stamp,
                        NavigationGroupPlanner* groups) {
    if (p.x<1 || p.z<1 || mLayers.empty()) return false;
    unsigned w=std::uint16_t(dx),h=std::uint16_t(dz);
    if (!w) w=1;
    if (!h) h=1;
    bool small=w<3 || h<3;
    bool custom=!small && !stamp.empty();
    // Original callers guarantee valid spans. Check them before capturing
    // or changing any layer, including the complete source stamp.
    if (custom && stamp.size()<w*h) return false;
    for (auto& layer:mLayers)
        if (!layer.bytes || p.x+w>layer.width || p.z+h>layer.height) return false;

    if (!mSaved.count(Packed(p))) {
        Snapshot saved{w,h,{}};
        saved.old.reserve(mLayers.size());
        for (auto layer:mLayers) {
            auto& backup=saved.old.emplace_back(w*h);
            for (unsigned z=0;z<h;++z)
                std::memcpy(backup.data()+z*w,Row(layer,p,z),w);             // 0xb54d80
        }
        mSaved.emplace(Packed(p),std::move(saved));                           // 0xb4f340
    }
    for (auto layer:mLayers) {
        for (unsigned z=0;z<h;++z) {
            auto* out=Row(layer,p,z);
            if (custom) {
                const auto* src=stamp.data()+z*w;
                for (unsigned x=0;x<w;++x)
                    if (src[x]) out[x]=src[x];                                // 0xb54e00
            } else {
                std::memset(out,small ? 0xfd:0xfe,w);                        // 0xb54e50
            }
        }
    }
    if (mEvents && !small) {
        SOCellPos high{std::int16_t(p.x+w),std::int16_t(p.z+h)};
        SOCellPos center{std::int16_t(p.x+w/2),std::int16_t(p.z+h/2)};
        if (groups) mEvents->AdjustGroups(*groups,center,p,high);
        mEvents->AdjustAgents(center,p,high);
    }
    return true;
}

bool PathObstacles::Contains(SOCellPos p) const {
    return mSaved.count(Packed(p))!=0;
}

bool PathObstacles::Covers(SOCellPos origin,SOCellPos cell) const {
    auto it=mSaved.find(Packed(origin));
    if (it==mSaved.end()) return false;
    return unsigned(cell.x-origin.x)<it->second.width &&
           unsigned(cell.z-origin.z)<it->second.height;
}

void PathObstacles::Restore(SOCellPos p,std::size_t index,const Snapshot& saved) {
    for (unsigned z=0;z<saved.height;++z)
        std::memcpy(Row(mLayers[index],p,z),saved.old[index].data()+z*saved.width,
                    saved.width);                                             // 0xb54dc0
}

bool PathObstacles::RestoreLayer(SOCellPos p,std::size_t index) {
    auto it=mSaved.find(Packed(p));
    if (it==mSaved.end() || index>=mLayers.size()) return false;
    Restore(p,index,it->second);
    return true;
}

bool PathObstacles::Remove(SOCellPos p) {
    auto it=mSaved.find(Packed(p));
    if (it==mSaved.end()) return false;
    for (std::size_t i=0;i<mLayers.size();++i) Restore(p,i,it->second);
    mSaved.erase(it);
    return true;
}
} // namespace Moho
