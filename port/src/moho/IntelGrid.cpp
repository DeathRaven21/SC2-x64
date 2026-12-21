#include "IntelGrid.h"
#include "GridLine.h"
#include "HeightMap.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Moho {
namespace {
int Dimension(int cells,int step) {
    if (step<=0) throw std::invalid_argument("CIntelGrid requires a positive step");
    return cells/step;
}
int Clip(int x,int extent) { return std::clamp(x,0,extent); }

// The x87 conversion takes the low 32 bits of a truncated 64-bit value.
int Truncate(double x) {
    return x>=-0x1p63 && x<0x1p63 ? int(unsigned(std::int64_t(x))) : 0;
}
// CVTTSS2SI returns the integer indefinite for unordered or overflowing input.
int Ticks(float seconds) {
    float ticks=seconds*10.f;
    return ticks>=-0x1p31f && ticks<0x1p31f ? int(ticks) : std::numeric_limits<int>::min();
}
} // namespace

int STIMap::Width() const { return Heights().Width()-1; }
int STIMap::Height() const { return Heights().Height()-1; }

bool CIntelGrid::CoversCells(gpg::Rect2i cells) const {
    const int right=std::min(Width(),cells.x1),bottom=std::min(Height(),cells.y1);
    for (int z=std::max(0,cells.y0);z<bottom;++z)
        for (int x=std::max(0,cells.x0);x<right;++x)
            if (Cell(x,z)>0) return true;
    return false;
}

IntelCell IntelCellAt(gpg::Vector3 position,int step) {
    const float scale=1.f/float(step);
    return {FloorToInt(position.x*scale),FloorToInt(position.z*scale)};
}

SDelayedSubVizInfo::SDelayedSubVizInfo(const SDelayedSubVizInfo& v) noexcept {
    *this=v;
}
SDelayedSubVizInfo& SDelayedSubVizInfo::operator=(const SDelayedSubVizInfo& v) noexcept {
    position={gpg::LoadX87(v.position.x),gpg::LoadX87(v.position.y),gpg::LoadX87(v.position.z)};
    radius=gpg::LoadX87(v.radius);
    ticks=v.ticks;
    return *this;
}

CIntelGrid::CIntelGrid(STIMap& map,int step)
    : mMap(&map),mWidth(Dimension(map.Width(),step)),mHeight(Dimension(map.Height(),step)),
      mCells(std::size_t(mWidth)*mHeight),mStep(step) {}

void CIntelGrid::Apply(gpg::Vector3 position,int cellRadius,bool add) {
    const auto center=IntelCellAt(position,mStep);
    const unsigned r=unsigned(cellRadius);
    const int left=Clip(int(unsigned(center.x)-r),mWidth);
    const int right=Clip(int(unsigned(center.x)+r),mWidth);
    for (int x=left;x<right;++x) {
        const unsigned dx=unsigned(center.x)-unsigned(x);
        const float squared=float(int(r*r-dx*dx));
        const unsigned span=unsigned(Truncate(std::sqrt(double(squared))));
        const int top=Clip(int(unsigned(center.z)-span),mHeight);
        const int bottom=Clip(int(unsigned(center.z)+span),mHeight);
        for (int z=top;z<bottom;++z) {
            auto& value=Cell(x,z);
            if (add) {
                if (value<127) ++value;
            } else if (value>-127) --value;
        }
    }
}

void CIntelGrid::Add(gpg::Vector3 position,unsigned radius) {
    Apply(position,int(radius/unsigned(mStep)),true);
}
void CIntelGrid::Remove(gpg::Vector3 position,unsigned radius) {
    Apply(position,int(radius/unsigned(mStep)),false);
}

void CIntelGrid::DelayRemoval(gpg::Vector3 position,unsigned radius,float seconds) {
    mDelayed.push_back({position,float(radius),Ticks(seconds)});
}

void CIntelGrid::Advance(int ticks) {
    auto it=mDelayed.begin();
    while (it!=mDelayed.end()) {
        it->ticks=int(unsigned(it->ticks)-unsigned(ticks));
        if (it->ticks>0) {
            ++it;
        } else {
            Apply(it->position,Truncate(double(it->radius)/mStep),false);
            it=mDelayed.erase(it);
        }
    }
}

} // namespace Moho
