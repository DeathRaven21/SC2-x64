#pragma once
#include "../src/moho/ObjectiveView.h"
#include "../src/moho/D3DResources.h"

namespace stockobjective {
using namespace Moho;
// Retain names and native scene layers without creating a display or
// contacting a graphics driver. All scene and font files are from the VFS.
struct Sheet : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {256,256,0}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
    bool Lock(unsigned&,void*&) override { return false; }
    bool Unlock() override { return false; }
};
struct Assets : ID3DDeviceResources {
    unsigned requests=0;
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* name,ResourceWatcher*,bool) override {
        if (!name || !*name) return {};
        ++requests;
        return std::make_shared<Sheet>();
    }
};
} // namespace stockobjective