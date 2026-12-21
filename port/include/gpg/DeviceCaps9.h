#pragma once
#include "Adapters.h"
#include <d3dx9.h>

namespace gpg::gal {

struct ProfileCalls9 {
    decltype(&D3DXGetVertexShaderProfile) vertex = D3DXGetVertexShaderProfile;
    decltype(&D3DXGetPixelShaderProfile) pixel = D3DXGetPixelShaderProfile;
};

DeviceContext QueryDeviceCaps9(IDirect3D9*, IDirect3DDevice9*, const Adapters9&,
                               const DeviceContext& requested, Diagnostics&, ProfileCalls9 = {});

} // namespace gpg::gal
