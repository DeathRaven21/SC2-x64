#pragma once
#include "ScopedWeakPtr.h"
#include "gpg/Geometry.h"
#include "gpg/managed_fastvector.h"

namespace Moho {
class Entity;
class Unit;

// Group the patrol and guard fields separately from the command links.
// The owner is the unit, so a new patrol can reuse the target cache.
struct UnitGuardState {
    gpg::Vector3 position{};                                                 // +0x7a4
    float goalMargin=0;                                                      // +0x8a0
    using Targets=gpg::managed_fastvector_n<ScopedWeakPtr<Entity>,20>;
    Targets targets;                                                         // +0x8c8, 0x7a29d0
    int scanTick=0;                                                          // +0x978
    void Refresh(Unit&);                                                     // 0x7a0ee0
    const Targets& Candidates(Unit&,unsigned interval);                        // 0x7a12e0
    gpg::Vector3 escortPosition{};                                           // +0x7e4
};
} // namespace Moho
