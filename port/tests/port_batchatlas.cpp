#include "../src/moho/BatchAtlas.h"
#include "../src/moho/D3DDevice.h"
#include "../src/moho/TextureVertex.h"
#include "batchatlas_fixture.h"

using namespace Moho;
using Ptr = std::shared_ptr<CD3DBatchTexture>;
using Rect = BatchAtlas::Rect;

struct Sheet final : ID3DTextureSheet {
    Backing storage;
    Sheet(U w, U h, U format, bool alternate) : storage(w, h, format, alternate) {}
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
    bool Lock(U& pitch, void*& data) override { return storage.Lock(pitch, data); }
    bool Unlock() override { storage.Unlock(); return true; }
};
struct Resources final : D3DDeviceServices {
    void RestoreResources(bool) override {}
    void LoseResources() override {}
    void ShutdownResources() override {}
    void ResetCache() override {}
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { return {}; }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*, Moho::ResourceWatcher*, bool) override { return {}; }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U w, U h, U format, bool alternate) override {
        return std::make_shared<Sheet>(w, h, format, alternate);
    }
};

static CD3DDevice device;
static std::unique_ptr<BatchAtlas> atlas;
static void Setup() {
    device.SetResources(std::make_unique<Resources>());
    atlas = std::make_unique<BatchAtlas>(device);
    Check(!atlas->Place({}));
}
static void Teardown() { atlas.reset(); }
static void RectOps(Rect a, Rect b) { std::printf("r%d%d%d ", a.Empty(), b.Empty(), a.Intersects(b)); }
static bool Valid(const Ptr& p) { return bool(p); }
static Ptr New(U w, U h, U pad, const Bytes& bytes) {
    auto data = std::make_shared<SBatchTextureData>();
    Check(data->Assign(w, h, bytes.data(), (w + 3) / 4 * 16));
    return std::make_shared<CD3DRawBatchTexture>(std::move(data), pad);
}
static void Drop(Ptr& ptr) { ptr.reset(); }
static void Place(const Ptr& ptr) {
    auto* bounds = atlas->Place(ptr);
    std::printf("place%u ", U(ptr.use_count()));
    if (bounds) floats::Print(*bounds);
}
static void Show(const std::shared_ptr<ID3DTextureSheet>& ref) {
    std::printf("sheet%u/%u ", static_cast<Sheet*>(ref.get())->storage.id, U(ref.use_count()));
}
static void GetSheet() { Show(atlas->GetSheet()); }
static void Clear() { atlas->Clear(); }
static void Direct(const Ptr& ptr) {
    TextureUV scale{}, bias{};
    Show(ptr->GetSheet(scale, bias, device));
    floats::Print(scale);
    floats::Print(bias);
}
static void Broadcast(U type, bool flag) {
    device.Broadcast({SD3DDeviceEvent::Type(type), flag});
}

#include "batchatlas_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 512); }
