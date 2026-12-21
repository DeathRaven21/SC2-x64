#include "NetNAT.h"
#include "gpg/RWeakPointerType.h"

namespace Moho {

struct INetNATTraversalProviderTypeInfo final : gpg::RType {
    INetNATTraversalProviderTypeInfo() {                                      // 0x4a8660
        gpg::RTYPE_Register(&typeid(INetNATTraversalProvider),this,
                           ".?AVINetNATTraversalProvider@Moho@@");
    }
    const char* GetName() const override { return "INetNATTraversalProvider"; } // 0x4a86d0
    void Init() override {                                                    // 0x4a86c0
        mSize=sizeof(INetNATTraversalProvider);
        Finish();
    }
};

void NET_RegisterNATReflection() {
    static INetNATTraversalProviderTypeInfo provider;
    static gpg::RWeakPointerType<INetNATTraversalProvider> weak(
        ".?AV?$weak_ptr@VINetNATTraversalProvider@Moho@@@boost@@");
}

} // namespace Moho
