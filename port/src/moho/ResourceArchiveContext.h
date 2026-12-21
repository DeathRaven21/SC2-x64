#pragma once
#include "Disk.h"
#include "ResourceFactory.h"
#include "gpg/Archive.h"

namespace Moho {

// The original calls the process-wide VFS on save and resource manager on
// load. Allow a specific archive to bind its own services on this thread.
class ResourceArchiveContext {
public:
    ResourceArchiveContext(gpg::WriteArchive&,CVirtualFileSystem&);
    ResourceArchiveContext(gpg::ReadArchive&,ResourceFactoryHost&);
    ResourceArchiveContext(const ResourceArchiveContext&)=delete;
    ResourceArchiveContext& operator=(const ResourceArchiveContext&)=delete;
    ~ResourceArchiveContext();

    static CVirtualFileSystem& Files(gpg::WriteArchive&);
    static ResourceFactoryHost& Resources(gpg::ReadArchive&);
private:
    static thread_local ResourceArchiveContext* head;
    ResourceArchiveContext* next;
    gpg::WriteArchive* writer=nullptr;
    gpg::ReadArchive* reader=nullptr;
    CVirtualFileSystem* files=nullptr;
    ResourceFactoryHost* resources=nullptr;
};

// 0x5d7290, 0x5d8630, 0x5da2d0. An object is identified by its virtual
// path. Deserialization resolves the shared owner without reading fields.
template<class T,std::shared_ptr<T> (*Load)(ResourceFactoryHost&,const char*)>
void RegisterSharedResourceArchive() {
    static gpg::SerSaveConstructHelper<T> save(
        [](gpg::WriteArchive* out,void* p,int,gpg::RRef*,gpg::SerSaveConstructResult* result) {
            auto& fs=ResourceArchiveContext::Files(*out);
            out->WriteString(fs.ToVirtual(static_cast<T*>(p)->mName.c_str()));
            result->mState=gpg::kTrackShared;
            result->mSaveFields=false;
        });
    static gpg::SerConstructHelper<T> load(
        [](gpg::ReadArchive* in,int,gpg::RRef*,gpg::SerConstructResult* result) {
            std::string name;
            in->ReadString(&name);
            auto entry=Load(ResourceArchiveContext::Resources(*in),name.c_str());
            result->SetShared(entry,gpg::RTYPE_Of<T>());
        },
        [](void* p) { delete static_cast<T*>(p); });
}
} // namespace Moho
