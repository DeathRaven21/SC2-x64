#include "gpg/DeviceD3D9.h"
#include "gpg/DeviceD3D10.h"

namespace gpg::gal {

Renderer* Device::Create(const DeviceContext& c) {
    return Create(c,DeviceCalls9{},DeviceCalls10{});
}

Renderer* Device::Create(const DeviceContext& c, const DeviceCalls9& d9, const DeviceCalls10& d10) {
    Destroy();                                                        // 0xb95e10
    switch (c.api) {
    case DeviceContext::D3D9: return static_cast<Renderer*>(Install<DeviceD3D9>(c,d9));
    case DeviceContext::D3D10: return static_cast<Renderer*>(Install<DeviceD3D10>(c,d10));
    default: return nullptr;
    }
}

} // namespace gpg::gal
