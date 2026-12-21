#pragma once
#include "Display.h"
#include <windows.h>
#include <d3d9.h>

namespace gpg::gal {

// 0xb9f300, 0xb9f280
D3DPRESENT_PARAMETERS PresentParameters(const DeviceContext&, unsigned index);
std::vector<D3DPRESENT_PARAMETERS> PresentParameters(const DeviceContext&);

} // namespace gpg::gal
