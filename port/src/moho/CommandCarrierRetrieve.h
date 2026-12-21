#pragma once
#include "CommandTask.h"
#include "EntitySet.h"

namespace Moho {
class CUnitCarrierRetrieve final : public CCommandTask {
public:
    CUnitCarrierRetrieve()=default;
    CUnitCarrierRetrieve(CCommandTask&,const UnitSet&);                        // 0x6d0a40
    ~CUnitCarrierRetrieve() override;                                          // 0x6d0b00
    int Execute() override;                                                    // 0x6d0c20

    bool mComplete=false;                                                      // +0x30
    UnitSet mRemaining;                                                        // +0x38
};
} // namespace Moho
