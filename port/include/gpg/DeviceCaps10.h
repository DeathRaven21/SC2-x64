#pragma once
#include "Adapters.h"
#include <d3d10.h>

namespace gpg::gal {

DeviceContext QueryDeviceCaps10(ID3D10Device*, const Adapters10&, const DeviceContext& requested);
DXGI_SWAP_CHAIN_DESC SwapChainDesc10(const Head&);

// Each successful CreateSwapChain transfers a reference to the caller.
// A failed creation keeps a null slot for the corresponding display head.
void CreateSwapChains10(IDXGIFactory*, ID3D10Device*, const DeviceContext&,
                        std::vector<IDXGISwapChain*>& chains);

} // namespace gpg::gal
