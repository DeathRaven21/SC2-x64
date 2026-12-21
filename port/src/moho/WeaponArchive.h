#pragma once

namespace Moho {
// Registers the constructors and fields of live weapons. Blueprint
// registration alone does not install these simulation callbacks.
void UNITWEAPON_RegisterReflection();
} // namespace Moho
