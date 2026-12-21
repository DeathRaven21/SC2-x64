#include "../src/moho/BatchFactory.h"
#include "batchfactory_fixture.h"

using namespace Moho;
using Ref = std::shared_ptr<SBatchTextureData>;

struct Host final : ResourceFactoryHost {
    ResourceFactoryBase* current = nullptr;
    void Register(ResourceFactoryBase& factory) override {
        Check(!current);
        current = &factory;
        std::printf("register ");
    }
    void Unregister(ResourceFactoryBase& factory) override {
        Check(current == &factory);
        current = nullptr;
        std::printf("unregister ");
    }
    std::shared_ptr<void> Get(const char* name, Moho::ResourceWatcher* watcher, gpg::RType* t) override {
        Check(current && current->mType == t);
        Check(!watcher);
        Lookup(name, 0);
        return current->LoadResource(name, t);
    }
} host;
static std::unique_ptr<SBatchTextureDataFactory> factory;
static gpg::RType* type;

static void Setup() {
    BATCHTEXTURE_RegisterReflection();
    BatchTextureLoader loader;
    loader.read = [](const char* name) -> gpg::MemBuffer<const char> {
        Read(name);
        return gpg::CopyMemBuffer(file.data(), U(file.size()));
    };
    {
        SBatchTextureDataFactory base(&host, {});
        Check(host.current == &base);
    }
    factory = std::make_unique<SBatchTextureDataFactory>(&host, loader);
    factory->Init();
    type = gpg::RTYPE_Of<SBatchTextureData>();
    Check(type && type == factory->mType && type == factory->mPreloadType);
    Check(type->mSize == sizeof(SBatchTextureData));
    std::printf("%s\n", type->GetName());
}
static void Teardown() {
    factory.reset();
    Check(!host.current);
}
static void Emit(const Ref& ref) {
    std::printf("n%u ", U(ref.use_count()));
    if (ref) {
        std::printf("%u/%u ", ref->width, ref->height);
        Dump(ref->bytes.data(), ref->bytes.size());
    }
}
static void Exercise(const char* path) {
    auto loaded = GetBatchTextureData(host, path);
    Emit(loaded);
    auto staged = factory->PreloadResource(path, type);
    auto finished = factory->FinalizeResource(path, type, staged, type);
    Check(staged == finished);
    auto converted = std::static_pointer_cast<SBatchTextureData>(finished);
    finished.reset();
    Emit(converted);
    staged.reset();
    Emit(converted);
    Check(!factory->LoadResource(nullptr, type));
}

#include "batchfactory_script.inc"
int main(int argc, char** argv) { return Run(argc > 1 ? std::atoi(argv[1]) : 128); }
