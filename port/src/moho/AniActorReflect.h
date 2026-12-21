#pragma once

namespace Moho {
// Register the actor, both pose identities and the manipulator pointer type.
// The caller registers each concrete manipulator present in a saved graph.
void ANIACTOR_RegisterReflection();
} // namespace Moho
