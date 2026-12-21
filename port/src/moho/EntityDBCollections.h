#pragma once

namespace Moho {
// The database writes per-prefix ID pools and an ordered list of borrowed
// entity pointers. The live entity map is responsible for their ownership.
void ENTITYDB_RegisterCollections();
} // namespace Moho
