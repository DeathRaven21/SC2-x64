#pragma once
#include "DebugOverlay.h"

namespace Moho {
class RDebugGpNav final : public RDebugOverlay {
public:
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RDebugGpNav>(); }
    void Draw(Sim&) override;                                                  // 0x72dd50
};
void RegisterGpNavOverlay();
} // namespace Moho
