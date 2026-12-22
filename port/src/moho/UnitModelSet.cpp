#include "UnitModelSet.h"
#include "ResourceManager.h"
#include <unordered_map>

namespace Moho::draw {
namespace {
// Alternate LOD meshes are shared by many instances. Avoid resolving one
// virtual file per tree. The view borrows these references for one Prepare
// call only, so a later frame can observe a replaced or newly available SCM.
class ViewMeshes final : public ResourceFactoryHost {
public:
    explicit ViewMeshes(ResourceFactoryHost& upstream) : source(upstream) {}
    void Register(ResourceFactoryBase& f) override { source.Register(f); }
    void Unregister(ResourceFactoryBase& f) override { source.Unregister(f); }
    std::shared_ptr<DeferredResource> Request(const char* name,gpg::RType* type) override {
        return source.Request(name,type);
    }
    std::shared_ptr<void> Get(const char* name,ResourceWatcher* watcher,gpg::RType* type) override {
        if (!name || watcher || type!=gpg::RTYPE_Of<RScmResource>()) return source.Get(name,watcher,type);
        auto& mesh=loaded[name];
        if (!mesh) mesh=source.Get(name,nullptr,type);
        return mesh;
    }
private:
    ResourceFactoryHost& source;
    std::unordered_map<std::string,std::shared_ptr<void>> loaded;
};
} // namespace

const UserMesh* UnitModelSet::Find(unsigned id) const {
    auto it=entries.find(id);
    if (it==entries.end() || !it->second.owner.Get() || !it->second.drawn) return nullptr;
    return &it->second.model;
}

UserMesh* UnitModelSet::LookupMesh(const UserEntity& entity) {
    auto it=entries.find(entity.mId.value);
    if (it==entries.end() || it->second.owner.Get()!=&entity) return nullptr;
    return &it->second.model;
}

UserModelView UnitModelSet::Inspect(const UserFrameReceiver::Record& record) {
    if (!record.object) return {record,nullptr};
    auto it=entries.find(record.object->mId.value);
    if (it==entries.end() || it->second.owner.Get()!=record.object.get() || !it->second.sampled)
        return {record,nullptr};
    return {record,&it->second.model};
}

void UnitModelSet::Clear() {
    visible.clear();
    visibility.Clear();
    entries.clear();
}

void UnitModelSet::Prepare(UserFrameReceiver& receiver,ResourceFactoryHost& host,
                           const Camera& camera,float fraction,const UserMeshOptions& settings) {
    visible.clear();
    const auto& records=receiver.Entries();
    // Clear attachment references before Sync can change the slot count.
    // A new instance reusing the same entity ID starts with fresh animation.
    auto found=records.begin();
    for (auto it=entries.begin();it!=entries.end();) {
        auto& slot=it->second;
        for (std::size_t j=0;j<slot.ornaments.Size();++j)
            visibility.Remove(slot.ornaments[j].model);
        while (found!=records.end() && found->first<it->first) ++found;
        if (found==records.end() || found->first!=it->first || slot.owner.Get()!=found->second.object.get() ||
            !found->second.data.mScmResource || !found->second.data.mMesh) {
            visibility.Remove(slot.model);
            it=entries.erase(it);
        } else ++it;
    }

    unsigned tick=unsigned(receiver.tick);
    ++stamp;
    struct Source { Entry* entry; const UserFrameReceiver::Record* record; };
    std::unordered_map<UserMesh*,Source> bodies;
    bodies.reserve(records.size());
    ViewMeshes shared(host);
    ResourceFactoryHost& models=dynamic_cast<ResourceManager*>(&host) ? shared : host;
    std::vector<UnitQueue::Object> children;
    auto sample=[&](Entry& e,const UserFrameReceiver::Record& r) {
        e.sampled=true;
        return e.model.Update(r,models,camera,tick,fraction,settings);
    };
    for (const auto& [id,r]:records) {
        const auto& d=r.data;
        if (!d.mMesh || !d.mScmResource || !r.object) continue;
        auto& slot=entries[id];
        slot.drawn=slot.sampled=false;
        if (!slot.owner.Get()) slot.owner.Set(r.object.get());
        auto& mesh=slot.model;
        auto* army=receiver.Player().Army((id>>20)&255);
        if (!mesh.Bind(r,army)) {
            visibility.Remove(mesh);
            continue;
        }
        auto& body=*mesh.body;
        UnitQueue::Object item{&mesh,d.mMesh,body.animated,mesh.materialSet,
                               body.primaryColor,body.secondaryColor};
        visibility.Set(item,d.mTransform44,d.mTransform28,r.object->mBlueprint,settings.fadeDistance);
        bodies.emplace(&mesh,Source{&slot,&r});
        if (d.mOrnaments.empty()) {
            if (slot.ornaments.Size()) slot.ornaments.Sync(d,nullptr,host,stamp-1);
            continue;
        }
        // An ornament has its own bounds. The parent's pose can be needed
        // even when the parent's geometry falls outside the view.
        if (body.shown) sample(slot,r);
        slot.ornaments.Sync(d,&mesh,host,stamp-1);
        if (!body.shown) continue;
        children.clear();
        slot.ornaments.Collect(mesh,host,camera,stamp,fraction,children,settings);
        for (auto& child:children) {
            const auto& world=child.mesh->transform;
            visibility.Set(child,world,world,nullptr,settings.fadeDistance);
        }
    }

    for (auto& item:visibility.Query(camera)) {
        auto it=bodies.find(item.mesh);
        if (it!=bodies.end()) {
            auto& slot=*it->second.entry;
            if (!slot.model.body->shown) continue;
            if (!slot.sampled) sample(slot,*it->second.record);
            if (!slot.model.resource) continue;
            slot.drawn=true;
        }
        visible.push_back(item);
    }
}
} // namespace Moho::draw
