#pragma once
#include "IdPool.h"
#include "ThreadSafeCountedObject.h"

namespace Moho {

// Installs the set and word-vector dependencies, ThreadSafeCountedObject,
// IdPool and its serializer before the first archive is constructed.
void IDPOOL_RegisterReflection();

} // namespace Moho
