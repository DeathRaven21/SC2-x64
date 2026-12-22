#include "WldTerrainRes.h"
#include "DrawMath.h"
#include "HeightMap.h"
#include <algorithm>
#include <limits>
#include "PathSearch.h"
#include "gpg/Bdf.h"
#include "../gpg/FloatMath.h"
#include <cmath>
#include <cstring>

namespace Moho {
namespace {
using gpg::LoadX87;

gpg::Vector4 Load(gpg::Vector4 v) {
    return {LoadX87(v.x),LoadX87(v.y),LoadX87(v.z),LoadX87(v.w)};
}

float Reciprocal(float value) {
    return std::fabs(value)<1.e-6f ? 0 : 1.f/value;
}
}

std::array<float,2> CWldTerrainRes::HeightLimits(int x,int z,int lod) const {
    auto range=Heights().Range(x,z,lod);
    return {range.low*(1.f/128.f),range.high*(1.f/128.f)};
}

gpg::AxisAlignedBox CWldTerrainRes::TileBounds(int x,int z,int lod) const {
    const auto range=HeightLimits(x,z,lod);
    const auto span=1u<<(unsigned(lod)&31);
    const float dx=float(std::min(span,unsigned(Heights().Width()-1)));
    const float dz=float(std::min(span,unsigned(Heights().Height()-1)));
    auto next=[](int value) {
        return value==std::numeric_limits<int>::max()?std::numeric_limits<int>::min():value+1;
    };
    // Only the tile size is limited to the map dimensions. The x86
    // path multiplies X in SSE and Z in extended precision.
    return {{float(x)*dx,range[0],float(double(z)*dz)},
            {float(next(x))*dx,range[1],float(double(next(z))*dz)}};
}

gpg::AxisAlignedBox CWldTerrainRes::Bounds() const {
    return TileBounds(0,0,Heights().LevelCount());
}

void CWldTerrainRes::SetSunDirection(gpg::Vector3 v) {
    mSunDirection={LoadX87(v.x),LoadX87(v.y),LoadX87(v.z)};
    draw::Normalize(mSunDirection);
}

void CWldTerrainRes::SetSunColor(gpg::Vector4 v) { mSunColor=Load(v); }
void CWldTerrainRes::SetShadowColor(gpg::Vector4 v) { mShadowColor=Load(v); }

void CWldTerrainRes::SetParametersA(const Parameters& p) {
    for (unsigned i=0;i<p.size();++i) mA[i]=LoadX87(p[i]);
}
void CWldTerrainRes::SetParametersB(const Parameters& p) {
    for (unsigned i=0;i<p.size();++i) mB[i]=LoadX87(p[i]);
}

bool CWldTerrainRes::InPlayableArea(gpg::Vector3 p) const {
    const auto& r=PlayableArea();
    return !(p.x<r.x0 || p.z<r.y0 || p.x>r.x1 || p.z>r.y1);
}

bool CWldTerrainRes::ReadInfo(const gpg::Bdf& file) {
    if (!file.Count() || file.Size(0)<0x1fc) return false;
    const auto* bytes=file.Data(0);
    auto word=[&](unsigned off) {
        std::uint32_t n;
        std::memcpy(&n,bytes+off,4);
        return n;
    };
    if (word(0)!=17) return false;
    auto f=[&](unsigned off) {
        float value;
        std::memcpy(&value,bytes+off,4);
        return value;
    };
    SetSunDirection({f(4),f(8),f(12)});
    SetSunColor({f(0x10),f(0x14),f(0x18),f(0x1c)});
    SetShadowColor({f(0x20),f(0x24),f(0x28),f(0x2c)});
    mParameterC4=LoadX87(f(0x1ec));
    SetWaterEnabled(word(0x30)!=0);
    SetWaterElevation(LoadX87(f(0xd8)));
    for (unsigned i=0;i<4;++i) SetWaterLevel(i,LoadX87(f(0xdc+4*i)));
    SetParametersA({f(0x104),f(0x108),f(0x10c),f(0x110),f(0x124),f(0x128),f(0x12c),f(0x13c),f(0x140)});
    SetParametersB({f(0x114),f(0x118),f(0x11c),f(0x120),f(0x130),f(0x134),f(0x138),f(0x144),f(0x148)});
    for (unsigned i=0;i<6;++i) mMovement[i]={f(0x34+8*i),f(0x38+8*i),f(0x74+4*i)};
    mWaterColor={f(0x64),f(0x68),f(0x6c),0};
    mWaterScales={f(0x8c),f(0x90),f(0x9c),f(0xa0)};
    mWaterLighting={f(0x94),f(0x98),f(0xa4),f(0xa8)};
    mWaterDepth={f(0xc4),f(0xc8),1.f/f(0xcc),1.f/f(0xd0)};
    mWaterWhiteCap={f(0xac),f(0xb0),f(0xbc)/f(0xd4)};
    float start=f(0xc0)/f(0xd4);
    mWaterWaves={start,1.f/start,f(0xb4),f(0xb8)};
    for (unsigned i=0;i<3;++i) mFlags[i]=word(0x1e0+4*i)!=0;
    mPointCloudPos={LoadX87(f(0x14c)),LoadX87(f(0x150)),LoadX87(f(0x154))};
    mPointCloudScale={Reciprocal(f(0x158)),Reciprocal(f(0x15c)),Reciprocal(f(0x160))};
    mParameter1D0=LoadX87(f(0x1a4));
    SCoordsVec2 wind{f(0x1f0),f(0x1f4)};
    NormalizePathDirection(wind);
    mWindDirection={wind.x,wind.z,f(0x1f8)};
    return true;
}
} // namespace Moho
