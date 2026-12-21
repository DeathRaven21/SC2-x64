#pragma once
#include "STIStates.h"
#include "gpg/Geometry.h"

namespace Moho {

// Only the payload selected by mType is present in the archive. Loading
// preserves the other fields of the destination object.
struct SSTITarget {
    ESTITargetType mType;
    EntId mEntity;
    gpg::Vector3 mPosition;
};
static_assert(sizeof(SSTITarget)==20);

void STITARGET_RegisterReflection();
} // namespace Moho
