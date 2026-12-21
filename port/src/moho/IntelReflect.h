#pragma once
#include "IntelGrid.h"

namespace Moho {
// Grid archives carry a reference to an existing simulation map and a step.
// The caller preregisters that map on both archives before saving or loading.
void INTELGRID_RegisterReflection();
}
