#pragma once
#include "gpg/fastvector.h"
#include "gpg/Geometry.h"

namespace Moho {
class Entity;

// Eight local samples fit on the stack for a box. Sphere hulls use one.
// Sampling a missing shape leaves any existing values intact.
struct EntityHull final : gpg::fastvector_n<gpg::Sphere,8> {
    void Sample(const Entity&);                                               // 0x761790
    void resize(std::size_t,const gpg::Sphere& fill={});                      // 0x763510
    void reserve(std::size_t);                                                // 0x7642d0
    gpg::Sphere* EraseRange(gpg::Sphere* first,gpg::Sphere* last);            // 0x7642f0
    void GrowInsert(std::size_t,gpg::Sphere* pos,const gpg::Sphere* first,
                    const gpg::Sphere* last);                                 // 0x7658f0
};
} // namespace Moho
