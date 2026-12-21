#pragma once
#include "CommandTask.h"
#include "ScopedWeakPtr.h"
#include "gpg/Geometry.h"

namespace Moho {
class CUnitCarrierLand final : public CCommandTask {
public:
    CUnitCarrierLand()=default;                                                // 0x6d11e0
    CUnitCarrierLand(CCommandTask&,Unit&);                                     // 0x6d1240
    ~CUnitCarrierLand() override;                                              // 0x6d1350
    int Execute() override;                                                   // 0x6d1590

    ScopedWeakPtr<Unit> mCarrier;                                              // +0x30
    bool mBoarded=false;                                                      // +0x38
    int mDelay=0;                                                             // +0x3c
    float mHeight=0;                                                          // +0x40
    gpg::Vector3 mPoint{},mDirection{},mApproach{};                            // +0x44, +0x50, +0x5c
};
CUnitCarrierLand* CreateCarrierLand(CCommandTask&,Unit*);                      // 0x6d1b30
} // namespace Moho
