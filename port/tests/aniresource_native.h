#pragma once
#include "aniresource_fixture.h"
#include "../src/moho/PrefetchSet.h"
#include "../src/moho/ResourceArchiveContext.h"
#include "../src/moho/ResourceManager.h"
#include "../src/moho/ScriptState.h"
#include "../src/moho/VirtualFileSystem.h"
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <thread>

namespace anires {
using namespace Moho;

struct Files : CVirtualFileSystem {
    std::string ToVirtual(const char* path) override { return Virtual(path); }
    std::string Resolve(const char* path,DiskFileInfo*) override { return anires::Resolve(path); }
    void Reset(const DiskMappings&,const char*) override { std::abort(); }
    void AddSearchPath(const char*,const std::string&,bool,const char*) override { std::abort(); }
    bool GetInfo(const char*,DiskFileInfo*) override { std::abort(); }
    std::vector<std::string> List(const char*,const char*,bool) override { std::abort(); }
    std::vector<std::string> ListDirectories(const char*) override { std::abort(); }
};
inline gpg::MemBuffer<char> Copy(const char* name) {
    Read(name);
    return gpg::CopyMemBuffer(input->data(),U(input->size()));
}
inline ResourceHooks Hooks() {
    ResourceHooks hooks;
    hooks.manual=true;
    hooks.resolve=Resolve;
    return hooks;
}

struct Prefetch : ResourceFactoryHost {
    gpg::RType* requested=nullptr;
    void Register(ResourceFactoryBase&) override { std::abort(); }
    void Unregister(ResourceFactoryBase&) override { std::abort(); }
    std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType*) override { std::abort(); }
    std::shared_ptr<DeferredResource> Request(const char* name,gpg::RType* t) override {
        Check(name==std::string("test") && !requested);
        requested=t;
        return {};
    }
};
inline void CheckGroup(gpg::RType* t,const std::string& group) {
    Prefetch prefetch;
    ScriptState vm;
    RegisterPrefetchBindings(vm.Get(),prefetch);
    Check(!vm.Run("local s=CreatePrefetchSet() s:Update({"+group+"={'test'}}) s:Reset()","@fixture"));
    Check(prefetch.requested==t);
}
template<class T> gpg::RType* Metadata() {
    auto* t=gpg::RTYPE_Of<T>();
    Check(t && t->mSize==sizeof(T) && t->mSerSaveConstructArgs && t->mSerLoadConstruct && t->mFuncs[2]);
    std::printf("%s %d\n",t->GetName(),t->mVersion);
    return t;
}

inline void Bindings(gpg::WriteArchive& out,Files& fs,FILE* f) {
    Files alt,third;
    gpg::BinaryWriteArchive nested(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
    bool missing=false;
    try { (void)ResourceArchiveContext::Files(nested); }
    catch (const std::runtime_error&) { missing=true; }
    Check(missing);
    DISK_SetFileSystem(std::make_unique<Files>());
    Check(&ResourceArchiveContext::Files(nested)==DISK_GetFileSystem());
    DISK_SetFileSystem(nullptr);
    {
        ResourceArchiveContext inner(out,alt),other(nested,third);
        std::thread thread([&] {
            ResourceArchiveContext isolated(out,fs);
            Check(&ResourceArchiveContext::Files(out)==&fs);
        });
        Check(&ResourceArchiveContext::Files(out)==&alt);
        Check(&ResourceArchiveContext::Files(nested)==&third);
        thread.join();
    }
    Check(&ResourceArchiveContext::Files(out)==&fs);
}
inline void Bindings(gpg::ReadArchive& in,ResourceManager& host) {
    Prefetch alternate;
    {
        ResourceArchiveContext nested(in,alternate);
        Check(&ResourceArchiveContext::Resources(in)==&alternate);
    }
    Check(&ResourceArchiveContext::Resources(in)==&host);
}
inline void* ReadAlias(gpg::ReadArchive& in,gpg::RType* type) {
    auto* p=in.ReadPointer(nullptr);
    Check(p==in.ReadPointer(nullptr));
    Check(p->mType==type && p->mState==gpg::kTrackShared && p->mObj==p->mShared.get());
    if (p->mObj) Check(p->mShared.use_count()==1);
    Check(!in.ReadPointer(nullptr)->mObj);
    return p->mObj;
}

// The optional archive check mounts one verified .scd. Exercise the
// default disk reader and VFS save path, then reload with a fresh owner.
template<class T,class Factory>
int Mounted(const char* archive,const char* scratch) {
    _setmode(_fileno(stdout),_O_BINARY);
    auto vfs=DISK_CreateFileSystem({},".");
    vfs->AddSearchPath(archive,"/",false);
    DISK_SetFileSystem(std::move(vfs));
    ResourceHooks hooks;
    hooks.manual=true;
    ResourceManager manager(nullptr,hooks);
    Factory factory(&manager);
    manager.Initialize();
    auto* type=gpg::RTYPE_Of<T>();
    gpg::SER_RunHelpers();
    std::shared_ptr<FILE> file(std::fopen(scratch,"w+b"),std::fclose);
    Check(bool(file));
    U count=0;
    {
        std::vector<std::shared_ptr<void>> keep;
        gpg::BinaryWriteArchive out(file);
        char entry[1024];
        while (std::fgets(entry,sizeof entry,stdin)) {
            entry[std::strcspn(entry,"\r\n")]=0;
            Check(*entry=='/' && !std::strstr(entry,"..") && !std::strchr(entry,':'));
            auto resource=manager.Get(entry,nullptr,type);
            Check(bool(resource));
            auto& name=static_cast<T*>(resource.get())->mName;
            auto virtualPath=DISK_GetFileSystem()->ToVirtual(name.c_str());
            Check(!_stricmp(virtualPath.c_str(),entry));
            for (int i=0;i<2;++i) out.WritePointer({resource.get(),type},gpg::kTrackShared,nullptr);
            out.WritePointer({nullptr,type},gpg::kTrackShared,nullptr);
            keep.push_back(resource);
            ++count;
        }
    }
    Check(count>0);
    std::rewind(file.get());
    {
        gpg::BinaryReadArchive in(file);
        ResourceArchiveContext context(in,manager);
        for (sequence=0;sequence<count;++sequence) {
            auto* value=static_cast<T*>(ReadAlias(in,type));
            Check(value);
            const auto& bytes=value->Bytes();
            U size=U(bytes.Size());
            Check(std::fwrite(&size,4,1,stdout)==1);
            Check(std::fwrite(bytes.mBegin,1,size,stdout)==size);
        }
    }
    file.reset();
    Check(!std::remove(scratch));
    manager.Shutdown();
    DISK_SetFileSystem(nullptr);
    return 0;
}
} // namespace anires
