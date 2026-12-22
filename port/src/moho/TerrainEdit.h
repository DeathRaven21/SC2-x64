#pragma once
#include "gpg/Rect.h"

namespace Moho {
class Sim;

// Input bounds include the last requested sample. Queued rectangles
// instead cover the affected cells and exclude the high bound.
void FlattenMapRect(Sim&,gpg::Rect2i,float height);                            // 0x87ea20
} // namespace Moho
