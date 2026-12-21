#pragma once
#include "CommandTask.h"
#include "ScopedWeakPtr.h"
#include "TransformReflect.h"

namespace Moho {
class CUnitCallLandTransport final : public CCommandTask {
public:
    CUnitCallLandTransport()=default;                                          // 0x6caa60
    CUnitCallLandTransport(CCommandTask&,Unit&);                               // 0x6caae0
    ~CUnitCallLandTransport() override;                                        // 0x6cac00
    int Execute() override;                                                   // 0x6cb050

    ScopedWeakPtr<Unit> mCarrier;                                              // +0x30
    float mTime=0;                                                            // +0x38
    VTransform mStart{{1,0,0,0},{}},mEnd{{1,0,0,0},{}};                       // +0x3c, +0x58
    bool mBoarded=false,mReserved=false;                                      // +0x74, +0x75
};
CUnitCallLandTransport* CreateCallLandTransport(CCommandTask&,Unit*);          // 0x6cafd0
} // namespace Moho
