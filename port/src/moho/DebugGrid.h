#pragma once
#include "DebugOverlay.h"

namespace Moho {
class RDebugGrid final : public RDebugOverlay {
public:
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RDebugGrid>(); } // 0x730c10
    void Draw(Sim&) override;                                                  // 0x731390
};

class RDebugRadar final : public RDebugOverlay {
public:
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RDebugRadar>(); } // 0x731460
    void Draw(Sim&) override;                                                  // 0x731be0
};

void RegisterGridOverlays();                                                   // 0x730c50, 0x7314a0
} // namespace Moho
