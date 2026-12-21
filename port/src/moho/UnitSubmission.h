#pragma once
#include "gpg/Geometry.h"
#include <cstddef>
#include <cstdint>

namespace Moho::draw {

// The depth queue uses the first material set. The color queue limits a
// requested set to the actual range before indexing a LOD's set array.
inline std::size_t UnitMaterialSet(int requested,std::size_t count,bool depth=false) {
    if (depth || !count || requested<=0) return 0;
    return std::size_t(requested)<count ? std::size_t(requested) : count-1;
}

inline gpg::Vector4 UnitTeamColor(std::uint32_t argb) {
    constexpr float k=.003921f; // 0x13b6650
    return {((argb>>16)&255)*k,((argb>>8)&255)*k,(argb&255)*k,(argb>>24)*k};
}

struct UnitGroupFlags {
    std::uint8_t layers=0; // 1 before water, 2 after water. No blueprint passes either test.
    std::uint8_t water=0;  // 1 below the surface, 2 above it.
    bool clip=false;
    void Set(bool mesh,bool after,bool clipped,int mask) {
        layers=mesh?(after?2:1):0;
        water=std::uint8_t(mask);
        clip=mesh && clipped;
    }
};

struct UnitSubmission {
    bool depth,water;
    unsigned layers,waterMask;

    // 0x9e2520 and 0x9e2770. Color passes split by the owning blueprint,
    // independently of alpha blending on a material within that model.
    template<class Groups,class Host>
    bool Draw(const Groups& order,Host& host) const {
        if (order.empty()) return true;
        host.Begin(depth);
        for (auto* group:order) {
            auto& flags=group->flags;
            if (!depth && flags.layers && !(layers&flags.layers)) continue;
            if (!(flags.water&waterMask)) continue;
            if (!depth) host.Colors(*group);
            const bool clip=water && flags.clip;
            if (clip) host.Clip(true);
            bool ok=host.Submit(*group,depth);
            if (clip) host.Clip(false);
            if (!ok) return false;
        }
        return true;
    }
};
} // namespace Moho::draw
