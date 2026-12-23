#include "D3DDeviceConsole.h"
#include "D3DDevice.h"
#include <cstdlib>

namespace Moho {
thread_local D3DCommandScope* D3DCommandScope::current=nullptr;

D3DCommandScope::D3DCommandScope(D3DShaderLibrary& s,ID3DDeviceResources& r)
    : previous(current),shaders(s),resources(r) { current=this; }

D3DCommandScope::~D3DCommandScope() { current=previous; }

D3DShaderLibrary* D3DCommandScope::Shaders() {
    return current?&current->shaders:CD3DDevice::Get().GetShaders();
}

ID3DDeviceResources* D3DCommandScope::Resources() {
    return current?&current->resources:CD3DDevice::Get().GetResources();
}

namespace {
void SetSamples(const ConsoleArgs& args) {                                       // 0x42fdb0
    if (args.size() != 2) return;
    auto& device = CD3DDevice::Get();
    if (device.GetRenderer() && device.GetClient()) device.SetSamples(std::atoi(args[1].c_str()));
}
void SetFiltering(const ConsoleArgs& args) {                                     // 0x42fe10
    if (args.size() != 2) return;
    auto* shaders = D3DCommandScope::Shaders();
    if (shaders) shaders->SetAnisotropicFiltering(unsigned(std::atoi(args[1].c_str())));
}
} // namespace

// Command descriptors at 0x15278f8..0x15279c7.
D3DDeviceCommands::D3DDeviceCommands(Console& c)
    : mGraphics(c,"graphics_Fidelity","current graphics fidelity setting",CD3DDevice::graphicsFidelity),
      mGraphicsSupported(c,"graphics_FidelitySupported","maximum graphics fidelity supported",
                         CD3DDevice::graphicsFidelitySupported),
      mShadow(c,"shadow_Fidelity","current shadow fidelity setting",CD3DDevice::shadowFidelity),
      mShadowSupported(c,"shadow_FidelitySupported","maximum shadow fidelity supported",
                       CD3DDevice::shadowFidelitySupported),
      mWater(c,"water_Fidelity","current water fidelity setting",CD3DDevice::waterFidelity),
      mWaterSupported(c,"water_FidelitySupported","maximum water fidelity supported",
                      CD3DDevice::waterFidelitySupported),
      mRefRast(c,"d3d_UseRefRast","Force D3d to do rasterization in software.",CD3DDevice::useRefRast),
      mSoftwareVP(c,"d3d_ForceSoftwareVP","Force D3d to do vertex processing in software.",
                  CD3DDevice::forceSoftwareVP),
      mNoPureDevice(c,"d3d_NoPureDevice","Use a non-pure D3D hardware device.",CD3DDevice::noPureDevice),
      mDebug(c,"d3d_ForceDirect3DDebugEnabled","Disable shader optimization and allow D3D debugging.",
             CD3DDevice::forceDebug),
      mCursor(c,"d3d_WindowsCursor","",CD3DDevice::windowsCursor),
      mSamples(c,"d3d_AntiAliasingSamples","",SetSamples),
      mFiltering(c,"d3d_SetAnisotropicFiltering","Sets the current anisotropic filtering value",SetFiltering) {}

} // namespace Moho
