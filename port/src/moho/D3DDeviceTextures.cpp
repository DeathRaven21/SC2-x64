#include "D3DDeviceResources.h"
#include "D3DDevice.h"
#include "Disk.h"
#include "Path.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include "gpg/Stream.h"
#include <cstring>
#include <map>

namespace Moho {
namespace {
constexpr char fallbackPath[] = "/textures/engine/b_fails_to_load.dds";             // 0x1340154
auto& TextureCache() {
    static std::map<std::string,std::shared_ptr<ID3DTextureSheet>> cache;        // 0x18f9754
    return cache;
}
void Missing(const char* path) {
    gpg::LOG_Printf("Can't find texture \"%s\" -- trying fallback.",path);
}
template<class T>
std::shared_ptr<T> Get(ResourceFactoryHost* host, const char* path, ResourceWatcher* watcher) {
    if (!host) return {};
    return std::static_pointer_cast<T>(host->Get(path,watcher,gpg::RTYPE_Of<T>()));
}
} // namespace

void CD3DDeviceResources::RegisterTextureFactories() {
    RegisterD3DTextureTypes();
    if (!mFiles) mFiles = std::make_unique<CD3DTextureResourceFactory>(*this,mCalls.read,mCalls.resources);
    if (!mDeferred) mDeferred = std::make_unique<CD3DDeferredTextureResourceFactory>(*this,mCalls.resources);
}

void CD3DDeviceResources::SetSkipLevels(uint32_t n) {
    mSkipLevels = n;
    mFileTextures.Each([&](auto& file) { file.Reload(mCalls.read); });
}
CD3DDeviceResources::Texture CD3DDeviceResources::File(std::shared_ptr<RD3DTextureResource> file) {
    if (file) file->MoveToTailOf(&mFileTextures);
    return file;
}
CD3DDeviceResources::Texture CD3DDeviceResources::LoadCachedTexture(
    const char* path,ResourceWatcher* watcher,bool fallback) {
    if (!path) return {};
    std::string key(path);
    for (char& ch : key) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';         // 0x44b330
    auto& cache = TextureCache();
    auto i = cache.find(key);
    if (i != cache.end()) return i->second;

    // Only the folded name participates in lookup, including for failed loads.
    auto* active = CD3DDevice::Get().GetResources();
    auto file = (active ? active : this)->LoadTexture(path,watcher,fallback);
    cache[std::move(key)] = file;
    return file;
}
void CD3DDeviceResources::ClearTextureCache() { TextureCache().clear(); }

CD3DDeviceResources::Texture CD3DDeviceResources::LoadTexture(
    const char* path,ResourceWatcher* watcher,bool fallback) {
    auto file = Get<RD3DTextureResource>(mCalls.resources,path,watcher);            // 0x44b370
    if (!file && fallback) {
        Missing(path);
        file = Get<RD3DTextureResource>(mCalls.resources,fallbackPath,nullptr);
    }
    return File(std::move(file));
}
CD3DDeviceResources::Texture CD3DDeviceResources::LoadDeferredTexture(
    const char* path,ResourceWatcher* watcher,bool fallback) {
    auto file = Get<RD3DDeferredTextureResource>(mCalls.resources,path,watcher);    // 0x44b450
    if (!file && fallback) {
        Missing(path);
        file = Get<RD3DDeferredTextureResource>(mCalls.resources,fallbackPath,watcher);
    }
    return file;
}
std::shared_ptr<DeferredResource> CD3DDeviceResources::RequestTexture(const char* path) {
    if (!mCalls.resources) return {};
    return mCalls.resources->Request(path,gpg::RTYPE_Of<RD3DTextureResource>());  // 0x44b150
}
CD3DDeviceResources::Texture CD3DDeviceResources::LoadUncachedTexture(const char* path) {
    if (!mFiles) return {};
    auto file = mFiles->Load(path);
    if (!file) {
        Missing(path);
        file = Get<RD3DTextureResource>(mCalls.resources,fallbackPath,nullptr);
    }
    return File(std::move(file));
}
CD3DDeviceResources::Texture CD3DDeviceResources::LoadTextureBytes(
    const char* path,const void* data,size_t size) {
    return std::make_shared<RD3DTextureResource>(*this,path,data,size);
}

void CD3DDeviceResources::OnDiskEvent(const SDiskWatchEvent& event) {
    if (event.action != 1 && event.action != 3 && event.action != 5) return;
    const char* path = event.path.c_str();
    const auto* extension = PATH_Extension(path);
    if (extension && _stricmp(extension,"hlsl") == 0) {
        gpg::LOG_Printf("Reloading HLSL shader: %s",path);
        if (mCalls.toVirtual) mCalls.toVirtual(path);
        else if (auto* fs = DISK_GetFileSystem()) fs->ToVirtual(path);
        // 0x4471ef fetches the library but does not invoke Recompile.
        if (mDevice) (void)mDevice->GetShaders();
        return;
    }
    mFileTextures.Each([&](auto& file) {
        if (_stricmp(path,file.mContext.name.c_str()) != 0) return;
        gpg::LOG_Printf("Reloading texture: %s",path);
        file.Reload(mCalls.read);
    });
}
void CD3DDeviceResources::DumpPreloadedTextures(gpg::Stream& output) {
    auto write = [&](const std::string& s) { output.WriteBlock(s.data(),uint32_t(s.size())); };
    uint32_t total = 0;
    mFileTextures.Each([&](auto& file) {
        auto n = uint32_t(file.mContext.bytes.Size());
        if (n) {
            write(gpg::STR_Printf("%12i: %s\n",int32_t(n),file.mContext.name.c_str()));
            total += n;
        }
    });
    write(gpg::STR_Printf("\nTOTAL: %i\n",int32_t(total)));
}
} // namespace Moho
