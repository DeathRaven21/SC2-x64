#pragma once
#include "ScmResource.h"
#include "ResourceFactory.h"

namespace Moho {
class CScmResourceFactory final : public ResourceFactory<RScmResource> {
public:
    using Reader=gpg::MemBuffer<char> (*)(const char*);
    explicit CScmResourceFactory(ResourceFactoryHost* host=nullptr,Reader read=nullptr)
        : ResourceFactory(host),mRead(read) {}
    std::shared_ptr<RScmResource> Load(const char*) override;                  // 0x5d8840
private:
    Reader mRead;
};

std::shared_ptr<RScmResource> GetScmResource(ResourceFactoryHost&,const char*,
                                              ResourceWatcher* watcher=nullptr); // 0x5d9300
void SCM_RegisterReflection();
} // namespace Moho
