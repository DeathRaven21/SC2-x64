#pragma once
#include "NavigationGroupState.h"
#include "SimVectorCount.h"
#include "../gpg/FloatMath.h"

namespace Moho::detail {
// 0xb403e0, 0xb41160. Only three bits of the flag byte are assigned.
// Link order is kept separately by NavigationGroupState::mOrder.
inline void CopyNavigationSlot(NavigationGroupSlot& dst,const NavigationGroupSlot& src) {
    auto high=dst.mFlags35&~7u;
    dst=src;
    dst.mFlags35=std::uint8_t(high|(src.mFlags35&7));
    for (auto* v:{&dst.mOffset,&dst.mUnknown14,&dst.mPrevious,&dst.mGoal}) {
        v->x=gpg::LoadX87(v->x);
        v->z=gpg::LoadX87(v->z);
    }
    dst.mUnknown2C=gpg::LoadX87(dst.mUnknown2C);
    dst.mDistanceSquared=gpg::LoadX87(dst.mDistanceSquared);
}

// 0xb40e10. Save an aliased source before shifting elements. Growth copies
// the whole vector. Otherwise the untouched prefix retains its original bits.
inline void InsertNavigationSlot(std::vector<NavigationGroupSlot>& slots,std::size_t at,
                                 const NavigationGroupSlot& value) {
    auto n=slots.size();
    if (at>n) throw std::out_of_range("navigation slot insertion");
    NavigationGroupSlot saved;
    CopyNavigationSlot(saved,value);
    if (n==slots.capacity()) {
        std::vector<NavigationGroupSlot> fresh;
        fresh.reserve(SimVectorAppendCapacity<0x40>(n));                       // 0xb41030, 0xb41360
        fresh.resize(n+1);
        CopyNavigationSlot(fresh[at],saved);
        for (std::size_t i=0;i<n;++i)
            CopyNavigationSlot(fresh[i+(i>=at)],slots[i]);                    // 0xb41610
        slots.swap(fresh);
    } else {
        slots.emplace_back();
        for (std::size_t i=n;i>at;--i) CopyNavigationSlot(slots[i],slots[i-1]);
        CopyNavigationSlot(slots[at],saved);
    }
}
} // namespace Moho::detail
