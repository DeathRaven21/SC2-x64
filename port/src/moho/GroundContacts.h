#pragma once
#include "PhysBody.h"
#include "gpg/fastvector.h"

namespace Moho {
// Ground contact records are distinct from the local spheres in EntityHull.
// Each world point is paired with the unadjusted terrain height.
struct GroundContacts final : gpg::fastvector_n<GroundContact,8> {
    void InsertRange(GroundContact* pos,const GroundContact* first,
                     const GroundContact* last);                              // 0x7bb950
    void Append(GroundContact value) {
        if (mEnd!=mCapacity) *mEnd++=value;
        else InsertRange(mEnd,&value,&value+1);
    }
};
} // namespace Moho
