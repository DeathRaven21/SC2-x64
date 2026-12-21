#include "../src/moho/BatchCache.h"
#include "../src/moho/BatchFactory.h"
#include "gpg/Log.h"
#include "batchcache_fixture.h"

using namespace Moho;
using Solid = BatchTextureCache::SolidPtr;
using File = BatchTextureCache::FilePtr;
struct Host final : ResourceFactoryHost {
    bool quiet = false;
    void Register(ResourceFactoryBase&) override {}
    void Unregister(ResourceFactoryBase&) override {}
    std::shared_ptr<void> Get(const char* path, Moho::ResourceWatcher* watcher, gpg::RType* type) override {
        Check(!watcher && type == gpg::RTYPE_Of<SBatchTextureData>());
        Byte bytes[256];
        if (quiet) std::memset(bytes, 0, sizeof bytes);
        else if (!Load(path, bytes)) return {};
        auto data = std::make_shared<SBatchTextureData>();
        Check(data->Assign(16, 16, bytes, 64));
        return data;
    }
} host;
struct Logger final : gpg::LogTarget {
    void OnMessage(int category, const std::string& text, const std::vector<std::string>&, int) override {
        Log(category, text.c_str());
    }
} logger;
static std::unique_ptr<BatchTextureCache> cache;
static void Setup() {
    BATCHTEXTURE_RegisterReflection();
    gpg::GetLogBuffer()->AddTarget(&logger);
    cache = std::make_unique<BatchTextureCache>(&host);
}
static void Teardown() {
    cache.reset();
    gpg::GetLogBuffer()->RemoveTarget(&logger);
}
static Solid GetColor(U color) { return cache->Solid(color); }
static File GetFile(const char* name, U pad) { return cache->File(name, pad); }
template<class T> static void Release(T& ref) { ref.reset(); }
template<class T> static bool Equal(const T& a, const T& b) { return a == b; }
static void Counts() {
    std::printf("cache%u/%u/%u ", U(cache->SolidCount()), U(cache->FileCount()), U(cache->UnusedCount()));
}
static void Inspect(const Solid& tex) {
    Byte pixels[20]{};
    tex->CopyTo(pixels, 20);
    std::printf("solid%u(%u,%u,%u,%u) ", U(tex.use_count()), tex->width, tex->height,
                tex->border, U(tex->AlphaAt(5, 2)));
    Dump(pixels, sizeof pixels);
}
static void Inspect(const File& tex) {
    if (!tex) return;
    std::printf("file%u(%s,%u,%u,%u,%u) ", U(tex.use_count()), tex->Name().c_str(), tex->width,
                tex->height, tex->border, U(tex->AlphaAt(0, 0)));
    Dump(tex->data->bytes.data(), 16);
}

#include "batchcache_script.inc"
int main(int argc, char** argv) {
    const int result = Run(argc > 1 ? std::atoi(argv[1]) : 512);
    // Surviving external owners must be independent of the cache.
    host.quiet = true;
    Solid color;
    File image;
    std::weak_ptr<CD3DFileBatchTexture> previous;
    {
        BatchTextureCache local(&host);
        color = local.Solid(0xA8123400);
        image = local.File("long-lived", 0);
        auto* original = image.get();
        previous = image;
        image.reset();
        Check(previous.expired() && local.UnusedCount() == 1);
        image = local.File("long-lived", 0);
        Check(original == image.get() && !local.UnusedCount());
    }
    Check(color->AlphaAt(0, 0) == 0xa8 && image->Name() == "long-lived");
    return result;
}
