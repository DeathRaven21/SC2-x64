#pragma once
#include "../src/moho/PrefetchSet.h"
#include "../src/moho/D3DTextureResource.h"
#include "../src/moho/BatchFactory.h"
#include "prefetch_trace.h"

namespace prefetchtest {
struct FakeRequest final : Moho::DeferredResource {
    FakeRequest(const char* path,gpg::RType* type,unsigned serial)
        : name(path),type(type),id(serial) {}
    ~FakeRequest() override { Release(id); }
    bool IsReady() const override { return true; }
    const char* GetName() const override { return name.c_str(); }
    gpg::RType* GetType() const override { return type; }
    std::string name;
    gpg::RType* type;
    unsigned id;
};
struct Requests final : Moho::ResourceFactoryHost {
    void Register(Moho::ResourceFactoryBase&) override { std::abort(); }
    void Unregister(Moho::ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,Moho::ResourceWatcher*,gpg::RType*) override { std::abort(); }
    std::shared_ptr<Moho::DeferredResource> Request(const char* name,gpg::RType* type) override {
        auto serial=prefetchtest::Request(type->GetName(),name);
        if (!serial) return {};
        return std::make_shared<FakeRequest>(name,type,serial);
    }
};
inline void Register() {
    Moho::RegisterTexturePrefetchTypes();
    Moho::RegisterPrefetchSetType();
}
} // namespace prefetchtest
