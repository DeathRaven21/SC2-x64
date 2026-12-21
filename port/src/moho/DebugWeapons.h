#pragma once
#include "DebugOverlay.h"

namespace Moho {
class RDebugWeapons final : public RDebugOverlay {
public:
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<RDebugWeapons>(); } // 0x734a00
    void Draw(Sim&) override;                                                  // 0x734b70
};

void RegisterWeaponsOverlay();                                                // 0x734a40
} // namespace Moho
