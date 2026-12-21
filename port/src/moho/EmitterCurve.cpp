#include "EmitterCurve.h"
#include "EffectRandom.h"
#include "gpg/Sort.h"
#include "gpg/Platform.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <limits>
#include <mutex>

namespace Moho {
namespace {
constexpr float infinity=std::numeric_limits<float>::infinity();              // 0x1068d70
}

CMersenneTwister EFX_CreateRandom(int64_t unixSeconds,uint32_t ticks) {
    return CMersenneTwister((unixSeconds>0x7fffd27f ? ~0u : uint32_t(unixSeconds))^ticks);
}

void SEfxCurve::Assign(const REmitterBlueprintCurve& source) {
    mKeys.ResetStorage();
    if (source.mKeys.empty()) {
        mMinimum={0,0};
        mMaximum={10,0};
        gpg::Vector3 key{5,0,0};
        mKeys.InsertRange(mKeys.end(),&key,&key+1);
        return;
    }
    mKeys.reserve(source.mKeys.size());
    for (const auto& input:source.mKeys) {
        gpg::Vector3 key{input.mX,input.mY,input.mZ};
        mKeys.InsertRange(mKeys.end(),&key,&key+1);
    }
    if (mKeys.size()>1)
        gpg::Sort(mKeys.begin(),mKeys.end(),[](const auto& a,const auto& b){ return a.x<b.x; });
    RecalculateBounds();
    mMinimum.x=0;
    mMaximum.x=source.mXRange;
}

double SEfxCurve::Evaluate(float x,CMersenneTwister& random) const {
    if (mKeys.empty()) return 0;
    const auto* p=mKeys.begin();
    while (p!=mKeys.end() && !(p->x>x)) ++p;
    const double noise=random.Unit()-0.5;
    if (p==mKeys.end()) return noise*p[-1].z+p[-1].y;
    if (p==mKeys.begin()) return noise*p->z+p->y;
    // The fraction is computed with scalar SSE. Values and spread are
    // interpolated separately on the 53-bit x87 stack.
    const float t=(x-p[-1].x)/(p->x-p[-1].x);
    const double spread=(double(p->z)-p[-1].z)*t+p[-1].z;
    const double value=(double(p->y)-p[-1].y)*t+p[-1].y;
    return value+noise*spread;
}

effect_detail::RandomSource& effect_detail::RandomSource::Get() {
    static const auto seconds=std::time(nullptr);
    static RandomSource source{{},EFX_CreateRandom(seconds,PLAT_GetTickCount())};
    return source;
}

double SEfxCurve::Evaluate(float x) const {
    auto& source=effect_detail::RandomSource::Get();
    std::lock_guard<std::mutex> lock(source.mutex);
    return Evaluate(x,source.generator);
}

bool SEfxCurve::IsConstant() const {
    return mKeys.size()==1 && std::fabs(mKeys[0].z)<0.001f;
}

float SEfxCurve::Peak() const {
    float result=-infinity;
    for (auto v:mKeys) {
        const float high=v.z*0.5f+v.y;
        if (high>result) result=high;
    }
    return result;
}

void SEfxCurve::RecalculateBounds() {
    mMinimum.y=infinity;
    mMaximum.y=-infinity;
    for (auto v:mKeys) {
        if (v.y<mMinimum.y) mMinimum.y=v.y;
        if (v.y>mMaximum.y) mMaximum.y=v.y;
    }
}

void SEfxCurve::SetRange(float lo,float hi) {
    // Keys are scaled about zero even when the requested lower bound is nonzero.
    const float factor=(hi-lo)/(mMaximum.x-mMinimum.x);
    for (auto& key:mKeys) key.x*=factor;
    mMinimum.x=lo;
    mMaximum.x=hi;
    RecalculateBounds();
}

void SEfxCurve::Replace(unsigned index,gpg::Vector3 key) {
    if (index && mKeys[index-1].x>key.x) key.x=mKeys[index-1].x;
    if (index+1<mKeys.size() && key.x>mKeys[index+1].x) key.x=mKeys[index+1].x;
    mKeys[index]=key;
    RecalculateBounds();
}

void SEfxCurve::Erase(unsigned index) {
    auto* at=mKeys.begin()+index;
    mKeys.EraseRange(at,at+1);
    RecalculateBounds();
}

void SEfxCurve::Insert(gpg::Vector3 key) {
    auto* pos=std::upper_bound(mKeys.begin(),mKeys.end(),key,                   // 0x56a600
                              [](auto a,auto b){ return a.x<b.x; });
    mKeys.InsertRange(pos,&key,&key+1);
    if (key.y<mMinimum.y) mMinimum.y=key.y;
    if (key.y>mMaximum.y) mMaximum.y=key.y;
}

const gpg::Vector3* SEfxCurve::Nearest(draw::Point2 p) const {
    const auto* best=mKeys.end();
    float distance=infinity;
    for (const auto& key:mKeys) {
        const float x=p.x-key.x,y=p.y-key.y;
        const double current=draw::Sqrt(x*x+y*y);
        if (current<distance) {
            distance=float(current);
            best=&key;
        }
    }
    return best;
}
} // namespace Moho
