#include "EntityAttach.h"
#include "Entity.h"
#include <algorithm>

namespace Moho {
namespace {
void SetAttachment(Entity& child,Entity* parent,int parentBone,int childBone,const VTransform& offset) {
    child.mParent.Set(parent);
    child.mParentBone=parentBone;
    child.mBone=childBone;
    child.mAttachOffset=VTransform::Load(offset);
}
} // namespace

AttachedEntities& EntityChildren(Entity& e) {
    return e.mAttachedEntities;
}

bool AttachEntity(Entity& child,Entity& parent,int parentBone,int childBone,const VTransform& offset) {
    if (child.mParent.Get()) return false;
    for (auto* p=&parent;p;p=p->mParent.Get()) if (p==&child) return false;
    auto& list=EntityChildren(parent);
    for (auto& link:list) if (link.Get()==&child) return false;
    list.emplace_back(&child);
    if (auto* thread=child.mThread;thread && thread->mWaiting) {
        thread->mPending=0;
        thread->StopWaiting();
    }
    SetAttachment(child,&parent,parentBone,childBone,offset);
    return true;
}

bool DetachEntity(Entity& child,Entity& parent) {
    auto& list=EntityChildren(parent);
    auto it=std::find_if(list.begin(),list.end(),[&](auto& item){return item.Get()==&child;});
    if (it==list.end()) return false;
    list.erase(it);
    SetAttachment(child,nullptr,-1,-1,{{1,0,0,0},{}});
    return true;
}
} // namespace Moho
