#include "BatchFactory.h"

namespace Moho {

struct SBatchTextureDataTypeInfo final : gpg::RType {
    SBatchTextureDataTypeInfo() {                                               // 0x44d660
        gpg::RTYPE_Register(&typeid(SBatchTextureData), this, ".?AUSBatchTextureData@Moho@@");
    }
    const char* GetName() const override { return "SBatchTextureData"; }         // 0x44d6d0
    void Init() override {                                                      // 0x44d6c0
        mSize = sizeof(SBatchTextureData);
        Finish();
    }
};

void BATCHTEXTURE_RegisterReflection() {
    static SBatchTextureDataTypeInfo descriptor;
}

std::shared_ptr<SBatchTextureData> GetBatchTextureData(ResourceFactoryHost& host, const char* path) {
    auto result = host.Get(path, nullptr, gpg::RTYPE_Of<SBatchTextureData>());
    return std::static_pointer_cast<SBatchTextureData>(result);
}

} // namespace Moho
