#pragma once
#include "ConsoleVariables.h"

namespace Moho {

class D3DDeviceCommands {
public:
    explicit D3DDeviceCommands(Console&);
private:
    TConVar<int> mGraphics, mGraphicsSupported, mShadow, mShadowSupported, mWater, mWaterSupported;
    TConVar<bool> mRefRast, mSoftwareVP, mNoPureDevice, mDebug, mCursor;
    CConFunc mSamples, mFiltering;
};

} // namespace Moho
