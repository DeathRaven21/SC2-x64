#pragma once
#include "LuaBindings.h"
#include "ResourceFactory.h"
#include <array>
#include <string>
#include <vector>

namespace Moho {
class LuaObject;

// A handle keeps its asynchronous request alive. The serialized identity
// consists of the request's name and resource type, never a host address.
class PrefetchHandleBase {
public:
    std::shared_ptr<DeferredResource> mData;
    bool IsReady() const { return !mData || mData->IsReady(); }              // 0x4d8590
    const char* GetName() const { return mData->GetName(); }
    gpg::RType* GetType() const { return mData->GetType(); }                  // 0x4d8560
};

class CPrefetchSet {
public:
    using Handles=std::vector<PrefetchHandleBase>;
    Handles mHandles;

    CPrefetchSet() = default;
    CPrefetchSet(const CPrefetchSet&) = delete;
    CPrefetchSet& operator=(const CPrefetchSet&) = delete;
    ~CPrefetchSet() { Reset(); }
    void Update(const LuaObject& groups,ResourceFactoryHost&);                // 0x4d17e0
    void Reset();                                                             // 0x4d1660
};

void RegisterPrefetchType(const char* group,gpg::RType* type);                 // 0x4d15c0
void RegisterTexturePrefetchTypes();
void RegisterPrefetchSetType();
extern const std::array<LuaBinding,3> PrefetchBindings;
void RegisterPrefetchBindings(lua_State*,ResourceFactoryHost&);
std::string ResolveResourcePath(const char* path,const char* source);          // 0x4d58a0

} // namespace Moho
