#include "STISnapshot.h"
#include <stdexcept>

namespace Moho {
namespace {
template<unsigned Stride,class T>
void ReserveVector(std::vector<T>& v,unsigned n) {
    if (n>0xffffffffu/Stride) throw std::length_error("vector<T> too long");
    v.reserve(n);
}
} // namespace

STIVectorCounts STISnapshotVectors::Counts() const {
    return {unsigned(mSounds.size()),unsigned(mArmies.size()),unsigned(mEntities.size()),
            unsigned(mUnits.size()),unsigned(mCommands.size()),unsigned(mResearch.size())};
}

void STISnapshotVectors::Reserve(const STIVectorCounts& sizes) {
    // Keep the original reservation order, including on a length error.
    // Legacy maxima use the strides of the 32-bit records.
    ReserveSoundRequests(mSounds,sizes.mSounds);                                // 0x61c430
    ReserveVector<0x1e0>(mArmies,sizes.mArmies);                              // 0x61c560
    ReserveVector<0x128>(mEntities,sizes.mEntities);                          // 0x61c6a0
    ReserveVector<0x460>(mUnits,sizes.mUnits);                                // 0x61c7e0
    ReserveVector<0x80>(mCommands,sizes.mCommands);                           // 0x61c920
    ReserveVector<0x10>(mResearch,sizes.mResearch);                           // 0x61ca30
}
} // namespace Moho
