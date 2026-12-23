#pragma once
#include "ConsoleVariables.h"

namespace Moho {

struct D3DShaderLibrary;
struct ID3DDeviceResources;

// A local window can own the library and pool independently of CD3DDevice.
// Borrow them while its console is active and restore the previous owner.
class D3DCommandScope {
    static thread_local D3DCommandScope* current;
    D3DCommandScope* previous;
    D3DShaderLibrary& shaders;
    ID3DDeviceResources& resources;
public:
    D3DCommandScope(D3DShaderLibrary&,ID3DDeviceResources&);
    ~D3DCommandScope();
    D3DCommandScope(const D3DCommandScope&)=delete;
    D3DCommandScope& operator=(const D3DCommandScope&)=delete;
    static D3DShaderLibrary* Shaders();
    static ID3DDeviceResources* Resources();
};

class D3DDeviceCommands {
public:
    explicit D3DDeviceCommands(Console&);
private:
    TConVar<int> mGraphics, mGraphicsSupported, mShadow, mShadowSupported, mWater, mWaterSupported;
    TConVar<bool> mRefRast, mSoftwareVP, mNoPureDevice, mDebug, mCursor;
    CConFunc mSamples, mFiltering;
};

} // namespace Moho
