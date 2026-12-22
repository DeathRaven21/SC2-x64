#include "UserOrnaments.h"
#include "ScmFactory.h"
#include "ScopedWeakPtr.h"

namespace Moho {
namespace {
std::shared_ptr<UserOrnaments::Item> Make(const SSTIEntityOrnamentInfo& info,
                                          ResourceFactoryHost& resources) {   // 0xaace30
    auto item=std::make_unique<UserOrnaments::Item>();
    item->id=info.mId;
    item->blueprint=info.mMesh;
    item->bone=int(info.mBone);
    item->offset=info.mTransform;
    item->keepOrientation=info.mUnknown31;
    item->model.scale=info.mScale;
    item->model.castShadow=info.mMesh && info.mMesh->mCastShadow;
    item->model.body=UserMesh::Body{{info.mScale,info.mScale,info.mScale},{}};
    item->model.body->blueprint=info.mMesh;
    if (info.mMesh && !info.mMesh->mLODs.empty()) {
        const auto& path=info.mMesh->mLODs.front().mMeshName;
        item->model.body->primary=GetScmResource(resources,path.c_str());
    }
    // The model and its control block are separate allocations. If acquiring
    // the control block fails, shared_ptr also releases the new model.
    return std::shared_ptr<UserOrnaments::Item>(item.release());               // 0xaada70, 0xaade10
}

UserMeshAttachment Attach(const UserOrnaments::Item& item,UserMesh& parent) {
    return {parent.transform,parent.pose.mMesh ? &parent.pose : nullptr,
            item.bone,item.offset,item.keepOrientation};
}
} // namespace

void UserOrnaments::Insert(Slots& slots,std::size_t index,std::size_t count,
                           const std::shared_ptr<Item>& source) {             // 0xaad420
    // The x86 slot holds two four-byte pointers. The original saves an
    // aliased source before moving the tail, even with spare capacity.
    InsertWeakRecords<0x1fffffffu>(slots,index,count,source);
}

void UserOrnaments::Erase(Slots& slots,std::size_t first,std::size_t last) {   // 0xaad280
    if (last>slots.size() || first>last) throw std::out_of_range("ornament range");
    if (first==last) return;
    auto end=std::copy(slots.begin()+last,slots.end(),slots.begin()+first);     // 0xaadb10
    for (auto it=end;it!=slots.end();++it) it->reset();                        // 0xaadbc0
    slots.erase(end,slots.end());
}

UserOrnaments::~UserOrnaments() { Erase(items,0,items.size()); }
UserOrnaments& UserOrnaments::operator=(UserOrnaments&& other) noexcept {
    if (this!=&other) {
        Erase(items,0,items.size());
        items=std::move(other.items);
    }
    return *this;
}

void UserOrnaments::Sync(const SSTIEntityVariableData& data,UserMesh* parent,ResourceFactoryHost& resources,
                         unsigned tick) {                                     // 0xaac5a0
    if (!parent || data.mOrnaments.empty()) {
        Erase(items,0,items.size());
        return;
    }
    auto size=data.mOrnaments.size();
    if (size>items.size()) Insert(items,items.size(),size-items.size(),{});
    else Erase(items,size,items.size());
    for (std::size_t i=0;i<items.size();++i) {
        const auto& source=data.mOrnaments[i];
        // Slots retain their creation parameters until the ID changes.
        if (!items[i] || items[i]->id!=source.mId) items[i]=Make(source,resources);
        auto& item=*items[i];
        auto& model=item.model;
        if (!model.PrimaryModel()) continue;
        item.visible=(parent->body ? parent->body->shown : data.mUnknown119) && source.mUnknown30;
        model.effect=source.mUnknown2C;
        auto a=Attach(item,*parent);
        if (!data.mScmResource) {                                            // 0xaab920
            a.skeleton=nullptr;
            a.parent=data.mTransform28;
        }
        auto world=a.Resolve();
        float s=model.scale;
        item.motion.SetTransforms(tick,world,world,*model.PrimaryModel(),{s,s,s});
    }
}

void UserOrnaments::Collect(UserMesh& parent,ResourceFactoryHost& resources,const draw::Camera& camera,
                            unsigned tick,float fraction,std::vector<draw::UnitQueue::Object>& out,
                            const UserMeshOptions& settings) {
    for (auto& p:items) {
        auto& item=*p;
        if (!item.visible) continue;
        auto& m=item.model;
        auto parentPose=Attach(item,parent);
        float s=m.scale;
        item.motion.Update(tick,fraction,*m.PrimaryModel(),{s,s,s},false,&parentPose);
        m.transform=item.motion.Transform();
        if (!m.SelectGeometry(*item.blueprint,m.PrimaryModel(),0,resources,camera,settings)) continue;
        m.tick=tick;
        m.fraction=fraction;
        out.push_back({&m,item.blueprint,false});
    }
}
} // namespace Moho
