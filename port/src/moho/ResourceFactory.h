#pragma once
#include "gpg/RType.h"
#include <cstdint>
#include <memory>

namespace Moho {

class ResourceFactoryBase;
class ResourceWatcher;
struct DeferredResource {
    virtual ~DeferredResource() = default;
    virtual bool IsReady() const = 0;
    virtual const char* GetName() const = 0;
    virtual gpg::RType* GetType() const { return nullptr; } // reflected prefetch handle
};

// The resource manager registers a factory during base construction and
// calls Init later, once all reflection descriptors are available.
struct ResourceFactoryHost {
    virtual ~ResourceFactoryHost() = default;
    virtual void Register(ResourceFactoryBase&) = 0;                            // 0x4d6570
    virtual void Unregister(ResourceFactoryBase&) = 0;                          // 0x4d6640
    virtual std::shared_ptr<DeferredResource> Request(const char*, gpg::RType*) {
        return {};                                                              // 0x4d8710
    }
    virtual std::shared_ptr<void> Get(const char* name, ResourceWatcher* watcher,
                                      gpg::RType* type) = 0;                   // 0x4d86c0
};

class ResourceFactoryBase {
public:
    explicit ResourceFactoryBase(ResourceFactoryHost* host = nullptr) : mHost(host) {
        if (mHost) mHost->Register(*this);
    }
    ResourceFactoryBase(const ResourceFactoryBase&) = delete;
    ResourceFactoryBase& operator=(const ResourceFactoryBase&) = delete;
    virtual ~ResourceFactoryBase() { if (mHost) mHost->Unregister(*this); }

    virtual void Init() = 0;
    virtual std::shared_ptr<void> LoadResource(const char*, gpg::RType*) = 0;
    virtual std::shared_ptr<void> PreloadResource(const char*, gpg::RType*) = 0;
    virtual std::shared_ptr<void> FinalizeResource(const char*, gpg::RType*,
                                                   std::shared_ptr<void>, gpg::RType*) = 0;
    gpg::RType* mType = nullptr;                                               // x86 +0x04
    gpg::RType* mPreloadType = nullptr;                                        // x86 +0x08

private:
    ResourceFactoryHost* mHost;                                                // borrowed
};

template<class T, class P>
class ResourceFactoryPreload : public ResourceFactoryBase {
public:
    using ResourceFactoryBase::ResourceFactoryBase;

    void Init() override {                                                     // 0x44fe00 for SBatchTextureData
        mPreloadType = gpg::RTYPE_Of<P>();
        mType = gpg::RTYPE_Of<T>();
    }
    std::shared_ptr<void> LoadResource(const char* path, gpg::RType*) override { // 0x44ff20
        return Load(path);
    }
    std::shared_ptr<void> PreloadResource(const char* path, gpg::RType*) override { // 0x44ffd0
        return Preload(path);
    }
    std::shared_ptr<void> FinalizeResource(const char* path, gpg::RType*, std::shared_ptr<void> data,
                                           gpg::RType*) override {             // 0x450080
        return Finalize(path, std::static_pointer_cast<P>(data));
    }
    virtual std::shared_ptr<T> Load(const char* path) = 0;
    virtual std::shared_ptr<P> Preload(const char* path) = 0;
    virtual std::shared_ptr<T> Finalize(const char* path, std::shared_ptr<P> data) = 0;
};

template<class T>
class ResourceFactory : public ResourceFactoryPreload<T, T> {
public:
    using ResourceFactoryPreload<T, T>::ResourceFactoryPreload;
    std::shared_ptr<T> Preload(const char* path) override { return this->Load(path); } // 0x44fe40
    std::shared_ptr<T> Finalize(const char*, std::shared_ptr<T> data) override { return data; } // 0x44fe70
};

} // namespace Moho
