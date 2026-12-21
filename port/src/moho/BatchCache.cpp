#include "BatchCache.h"
#include "BatchFactory.h"
#include "gpg/Log.h"
#include <algorithm>
#include <cstring>
#include <map>
#include <mutex>

namespace Moho {

void CD3DSolidBatchTexture::CopyTo(void* dest, uint32_t) const {
    const uint16_t alpha = uint16_t(mColor >> 24) * 0x101;
    const uint16_t rgb = uint16_t(((mColor >> 8) & 0xf800) | ((mColor >> 5) & 0x07e0) |
                                  ((mColor >> 3) & 0x001f));
    const uint16_t block[]{alpha, 0, 0, 0, rgb, rgb, 0, 0};
    std::memcpy(dest, block, sizeof block);
}

struct BatchTextureCache::State : std::enable_shared_from_this<State> {
    template<class T> struct Entry {
        T* object;
        std::weak_ptr<T> weak;
    };
    static constexpr std::size_t Capacity = 30;
    std::recursive_mutex lock;                                                    // 0x18ccc7c
    std::map<uint32_t, Entry<CD3DSolidBatchTexture>> solids;                      // 0x18ccc90
    std::map<CD3DFileBatchTexture::Key, Entry<CD3DFileBatchTexture>> files;        // 0x18ccc9c
    std::vector<FilePtr> unused;                                                  // 0x1527a28

    State() { unused.reserve(Capacity); }

    void Remove(CD3DSolidBatchTexture* texture) {                                 // 0x44d260
        std::lock_guard guard(lock);
        auto it = solids.find(texture->Color());
        if (it != solids.end() && it->second.object == texture) solids.erase(it);
    }

    FilePtr Own(CD3DFileBatchTexture* file) {
        return FilePtr(file, [state = weak_from_this()](CD3DFileBatchTexture* p) {
            if (auto cache = state.lock()) cache->Return(p);
            else delete p;
        });
    }

    void Return(CD3DFileBatchTexture* file) {                                     // 0x44dea0
        std::lock_guard guard(lock);
        auto it = files.find(file->mKey);
        // A concurrent lookup may have replaced an expired weak entry.
        if (it == files.end() || it->second.object != file) {
            delete file;
            return;
        }
        if (file->mCached) {
            files.erase(it);
            delete file;
            return;
        }

        // The last external owner releases its control block. A fresh block
        // now owns the same texture in the 30-entry unused list.
        file->mCached = true;
        try {
            auto idle = Own(file);
            if (unused.size() == Capacity) unused.pop_back();                      // 0x44fab0
            unused.insert(unused.begin(), idle);
            it->second.weak = idle;
        } catch (const std::bad_alloc&) {
            // A failed shared_ptr construction invokes its deleter and
            // re-enters the cached branch above. No ownership remains.
        }
    }

    void Reuse(const FilePtr& texture) {                                          // 0x44fb70
        auto it = std::find(unused.begin(), unused.end(), texture);
        if (it != unused.end()) unused.erase(it);
        texture->mCached = false;
    }
};

BatchTextureCache::BatchTextureCache(ResourceFactoryHost* host)
    : mState(std::make_shared<State>()), mHost(host) {}

BatchTextureCache& BatchTextureCache::Get() {
    static BatchTextureCache cache;
    return cache;
}

BatchTextureCache::SolidPtr BatchTextureCache::Solid(uint32_t argb) {
    std::lock_guard guard(mState->lock);
    auto it = mState->solids.find(argb);
    if (it != mState->solids.end()) {
        if (auto existing = it->second.weak.lock()) return existing;
    }
    SolidPtr result(new CD3DSolidBatchTexture(argb), [state = mState->weak_from_this()](auto* p) {
        if (auto cache = state.lock()) cache->Remove(p);
        delete p;
    });
    mState->solids[argb] = {result.get(), result};
    return result;
}

BatchTextureCache::FilePtr BatchTextureCache::File(const char* name, uint32_t border) {
    return mHost ? File(*mHost, name, border) : FilePtr{};
}

BatchTextureCache::FilePtr BatchTextureCache::File(ResourceFactoryHost& host, const char* name, uint32_t border) {
    std::lock_guard guard(mState->lock);
    CD3DFileBatchTexture::Key key{border, name};
    auto it = mState->files.find(key);
    if (it != mState->files.end()) {
        if (auto existing = it->second.weak.lock()) {
            if (existing->mCached) mState->Reuse(existing);
            return existing;
        }
    }
    auto data = GetBatchTextureData(host, name);
    if (!data) {
        gpg::LOG_Printf("Unable to load texture from file: %s", name);
        return {};
    }
    auto result = mState->Own(new CD3DFileBatchTexture(std::move(data), key));
    mState->files[key] = {result.get(), result};
    return result;
}

std::size_t BatchTextureCache::SolidCount() const {
    std::lock_guard guard(mState->lock);
    return mState->solids.size();
}
std::size_t BatchTextureCache::FileCount() const {
    std::lock_guard guard(mState->lock);
    return mState->files.size();
}
std::size_t BatchTextureCache::UnusedCount() const {
    std::lock_guard guard(mState->lock);
    return mState->unused.size();
}

} // namespace Moho
