#include "../src/moho/AnimTexture.h"
#include "../src/moho/TextureVertex.h"
#include "animtex_fixture.h"

using namespace Moho;
struct Sheet final : ID3DTextureSheet {
    unsigned id;
    explicit Sheet(unsigned i) : id(i) {}
    ~Sheet() override { --live; }
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Resources final : ID3DDeviceResources {
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path, Moho::ResourceWatcher* watcher, bool fallback) override {
        Check(!watcher);
        unsigned id = RecordLoad(path, 0, fallback);
        return id ? std::make_shared<Sheet>(id) : nullptr;
    }
} resources;

using Ptr = CountedPtr<CAnimTexture>;
static void Setup() {
    auto* object = new CountedObject;
    Check(!object->mRefCount);
    object->AddRef();
    object->AddRef();
    object->Release();
    Check(object->mRefCount == 1);
    object->Release();
}
static void Teardown() {}
static void Increment(std::string name) {
    bool changed = IncrementTextureName(name);
    std::printf("N(%d,%s)", changed, name.c_str());
}
static void Numbers(float value, float divisor) {
    floats::Print(FloatRemainder(value, divisor));
    floats::Print(FloatModulo(value, divisor));
}
static void Vertex(float* p, unsigned color, float* uv) {
    floats::Print(TextureVertex({p[0], p[1], p[2]}, color, {uv[0], uv[1]}));
}
static Ptr Get(const char* key) { return CAnimTexture::Get(key, resources, Exists); }
static bool operator==(const Ptr& a, const Ptr& b) { return a.get() == b.get(); }
static bool operator!=(const Ptr& a, const Ptr& b) { return !(a == b); }
static const std::string& Name(const Ptr& p) { return p->Name(); }
static unsigned Count(const Ptr& p) { return p->mRefCount; }
static unsigned Frames(const Ptr& p) { return unsigned(p->FrameCount()); }
static void Drop(Ptr& p) { p.reset(); }
static void Fetch(const Ptr& p, float value) {
    auto frame = p->GetFrame(value);
    auto copy = frame;
    CAnimTexture::Frame other;
    other = copy;
    std::printf(" F%u/%u", frame ? static_cast<Sheet*>(frame.get())->id : 0, unsigned(frame.use_count()));
}
#include "animtex_script.inc"

int main(int argc, char** argv) {
    int result = Run(argc > 1 ? std::atoi(argv[1]) : 448);
    // A fully populated suffix cycle would loop forever in the original.
    struct Cycle final : ID3DDeviceResources {
        unsigned calls = 0;
        std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*, Moho::ResourceWatcher*, bool) override {
            ++calls;
            return {};
        }
    } cycle;
    auto animation = CAnimTexture::Get("tile4.dds", cycle, [](const char*, bool) { return true; });
    Check(animation->FrameCount() == 10 && cycle.calls == 10);
    return result;
}
