#include "ScmFactory.h"
#include "PrefetchSet.h"
#include "ResourceArchiveContext.h"
#include <type_traits>

namespace Moho {

std::shared_ptr<RScmResource> CScmResourceFactory::Load(const char* path) {
    return RScmResource::Create(path,(mRead ? mRead : DISK_CopyFile)(path));
}

std::shared_ptr<RScmResource> GetScmResource(ResourceFactoryHost& host,const char* path,
                                              ResourceWatcher* watcher) {
    return std::static_pointer_cast<RScmResource>(host.Get(path,watcher,gpg::RTYPE_Of<RScmResource>()));
}

namespace {
template<class T> class Descriptor final : public gpg::RType {
public:
    Descriptor(const char* n,const char* key) : name(n) { gpg::RTYPE_Register(&typeid(T),this,key); }
    const char* GetName() const override { return name; }
    void Init() override {
        mSize=sizeof(T);
        if constexpr (std::is_same_v<T,CAniResourceSkel> || std::is_same_v<T,CAniDefaultSkel>) {
            auto* base=gpg::RTYPE_Of<CAniSkel>();
            AddBase({base->GetName(),base,0});                                 // 0x5d9280, 0x5f6e00
        }
        Finish();
    }
private:
    const char* name;
};

std::shared_ptr<RScmResource> LoadMesh(ResourceFactoryHost& host,const char* path) {
    return GetScmResource(host,path);
}

void SaveSkeleton(gpg::WriteArchive* out,void* p,int,gpg::RRef*,gpg::SerSaveConstructResult* result) {
    auto& fs=ResourceArchiveContext::Files(*out);                              // 0x5d7290
    out->WriteString(fs.ToVirtual(static_cast<CAniResourceSkel*>(p)->mName.c_str()));
    result->mState=gpg::kTrackShared;
    result->mSaveFields=false;
}

void LoadSkeleton(gpg::ReadArchive* in,int,gpg::RRef*,gpg::SerConstructResult* result) {
    std::string name;
    in->ReadString(&name);                                                    // 0x5d73c0
    auto mesh=GetScmResource(ResourceArchiveContext::Resources(*in),name.c_str());
    // Both concrete skeleton types restore the shared base descriptor.
    // A missing mesh has no skeleton. Avoid the original null dereference.
    result->SetShared(mesh ? mesh->Skeleton() : nullptr,gpg::RTYPE_Of<CAniSkel>());
}

void SaveDefault(gpg::WriteArchive*,void*,int,gpg::RRef*,gpg::SerSaveConstructResult* result) {
    result->mState=gpg::kTrackOwned;                                          // 0x5ed990
    result->mSaveFields=false;
}
void LoadDefault(gpg::ReadArchive*,int,gpg::RRef*,gpg::SerConstructResult* result) {
    result->SetShared(DefaultSkel(),gpg::RTYPE_Of<CAniSkel>());                // 0x5edaa0
}
} // namespace

void SCM_RegisterReflection() {
    static Descriptor<CAniSkel> base("CAniSkel",".?AVCAniSkel@Moho@@");
    static Descriptor<CAniDefaultSkel> root("CAniDefaultSkel",".?AVCAniDefaultSkel@Moho@@");
    static Descriptor<CAniResourceSkel> skel("CAniResourceSkel",".?AVCAniResourceSkel@Moho@@");
    static Descriptor<RScmResource> mesh("RScmResource",".?AVRScmResource@Moho@@");
    static gpg::SerSaveConstructHelper<CAniResourceSkel> save(SaveSkeleton);
    static gpg::SerConstructHelper<CAniResourceSkel> load(LoadSkeleton,
        [](void* p) { delete static_cast<CAniResourceSkel*>(p); });
    RegisterSharedResourceArchive<RScmResource,LoadMesh>();
    static gpg::SerSaveConstructHelper<CAniDefaultSkel> saveDefault(SaveDefault);
    static gpg::SerConstructHelper<CAniDefaultSkel> loadDefault(LoadDefault,
        [](void* p) { delete static_cast<CAniDefaultSkel*>(p); });
    RegisterPrefetchType("models",gpg::RTYPE_Of<RScmResource>());               // 0x106a550
}
} // namespace Moho
