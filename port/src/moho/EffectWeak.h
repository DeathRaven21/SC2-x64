#pragma once
#include "RWeakPtrType.h"
#include "RuntimeEffect.h"

namespace Moho {
// Collision beams and active ability tasks refer to the same weak slots.
inline void EFFECT_RegisterWeak() {
    RegisterRuntimeEffects();
    static RWeakPtrType<IEffect> weak(".?AV?$WeakPtr@VIEffect@Moho@@@Moho@@");
}
} // namespace Moho