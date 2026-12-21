#include "ResourceArchiveContext.h"
#include "ResourceManager.h"

namespace Moho {
thread_local ResourceArchiveContext* ResourceArchiveContext::head=nullptr;

ResourceArchiveContext::ResourceArchiveContext(gpg::WriteArchive& out,CVirtualFileSystem& fs)
    : next(head),writer(&out),files(&fs) { head=this; }
ResourceArchiveContext::ResourceArchiveContext(gpg::ReadArchive& in,ResourceFactoryHost& host)
    : next(head),reader(&in),resources(&host) { head=this; }
ResourceArchiveContext::~ResourceArchiveContext() {
    auto** link=&head;
    while (*link && *link!=this) link=&(*link)->next;
    if (*link) *link=next;
}

CVirtualFileSystem& ResourceArchiveContext::Files(gpg::WriteArchive& out) {
    for (auto* entry=head;entry;entry=entry->next)
        if (entry->writer==&out) return *entry->files;
    auto* fs=DISK_GetFileSystem();
    if (!fs) throw std::runtime_error("resource archive has no virtual filesystem");
    return *fs;
}
ResourceFactoryHost& ResourceArchiveContext::Resources(gpg::ReadArchive& in) {
    for (auto* entry=head;entry;entry=entry->next)
        if (entry->reader==&in) return *entry->resources;
    return ResourceManager::Get();
}
} // namespace Moho
