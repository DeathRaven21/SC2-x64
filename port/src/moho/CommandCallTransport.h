#pragma once
#include "CommandTask.h"
#include "ScopedWeakPtr.h"
#include "TransformReflect.h"

namespace Moho {
class CUnitCallTransport final : public CCommandTask {
public:
    CUnitCallTransport()=default;                                              // 0x6ca060
    CUnitCallTransport(CCommandTask&,Unit&);                                   // 0x6ca0e0
    ~CUnitCallTransport() override;                                            // 0x6ca200
    int Execute() override;                                                   // 0x6ca660

    ScopedWeakPtr<Unit> mCarrier;                                              // +0x30
    bool mBoarded=false;                                                       // +0x38
    float mTime=0;                                                         // +0x3c
    VTransform mStart{{1,0,0,0},{}},mEnd{{1,0,0,0},{}};                                               // +0x40, +0x5c
    int mRetries=0;                                                           // +0x78
};
CUnitCallTransport* CreateCallTransport(CCommandTask&,Unit*);                  // 0x6ca5e0
} // namespace Moho
