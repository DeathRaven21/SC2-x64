#pragma once
#include "DebugOverlay.h"

namespace Moho {
class RDebugCollision final : public RDebugOverlay {
public:
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RDebugCollision>(); } // 0x72c190
    void Draw(Sim&) override;                                                  // 0x72c410
};

void RegisterCollisionOverlay();                                               // 0x72c1d0
} // namespace Moho
