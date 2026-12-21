#pragma once
#include "BatchTexture.h"
#include "ResourceFactory.h"
#include <utility>

namespace Moho {

void BATCHTEXTURE_RegisterReflection();

class SBatchTextureDataFactory final : public ResourceFactory<SBatchTextureData> {
public:
    SBatchTextureDataFactory(ResourceFactoryHost* host, BatchTextureLoader loader)
        : ResourceFactory(host), mLoader(std::move(loader)) {}                   // 0x44ed20, 0x44edc0

    std::shared_ptr<SBatchTextureData> Load(const char* path) override {
        return SBatchTextureData::Load(path, mLoader);                           // 0x44d8f0
    }

private:
    BatchTextureLoader mLoader;
};

std::shared_ptr<SBatchTextureData> GetBatchTextureData(ResourceFactoryHost&, const char* path); // 0x4538c0

} // namespace Moho
