#include "UISceneInterface.h"
#include "ScopedWeakPtr.h"
#include <vector>

namespace Moho {
namespace {
auto& Interfaces() {
    static std::vector<UISceneInterface*> entries;                            // 0x18f2440
    return entries;
}
} // namespace

UISceneInterface::UISceneInterface(const char* name) {
    mName.Assign(name);
    auto& entries=Interfaces();                                                // 0xb26dc0
    if (entries.size()<entries.capacity()) entries.push_back(this);
    else InsertWeakRecords<0x3fffffffu>(entries,entries.size(),1,this);          // 0xb2c460
}

UISceneInterface::~UISceneInterface() {
    auto& entries=Interfaces();
    if (entries.empty()) return;
    // 0xb226e0 retires the first entry unconditionally. If a host is
    // destroyed out of order, leave its slot inert until it reaches the front.
    entries.erase(entries.begin());
    for (auto& entry:entries) if (entry==this) entry=nullptr;
}

UISceneInterface* UISceneInterface::Find(const char* name) {
    for (auto* entry:Interfaces())
        if (entry && gpg::ByteString::Equal(entry->mName.Data(),name)) return entry;
    return nullptr;
}
} // namespace Moho
