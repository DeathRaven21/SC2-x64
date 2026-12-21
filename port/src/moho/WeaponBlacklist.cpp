#include "UnitWeapon.h"
#include "BlueprintType.h"
#include "BoundsTree.h"
#include "Entity.h"
#include "gpg/RVectorType.h"

// The record's link belongs to the Entity chain, including for Unit targets.
// Preserve its position across insertion, reallocation and vector erasure.
namespace gpg {
template<> void RVectorType<Moho::SBlackListInfo>::SetCount(void* p,unsigned count) const {
    auto& v=*static_cast<Vector*>(p);
    if (count>v.size()) Moho::InsertWeakRecords<0x15555555u>(v,v.size(),count-v.size(),{});
    else if (count<v.size()) v.erase(v.begin()+count,v.end());
}
} // namespace gpg

namespace Moho {
// 0x7e75d0. The archive and explicit reservations copy from low to high
// addresses. A shared target therefore sees the last copy first.
void UnitWeapon::ReserveBlacklist(unsigned count) {
    if (count>0x15555555u) throw std::length_error("vector<T> too long");
    if (count<=mBlackList.capacity()) return;
    std::vector<SBlackListInfo> copy;
    copy.reserve(count);
    for (const auto& item:mBlackList) copy.push_back(item);
    mBlackList.swap(copy);
}

void UnitWeapon::BlacklistTarget(Entity* target) {
    for (auto& item:mBlackList)
        if (item.mEntity.Get()==target) {
            item.mTicks=10;
            return;
        }
    InsertWeakRecords<0x15555555u>(mBlackList,mBlackList.size(),1,
        SBlackListInfo{ScopedWeakPtr<Entity>(target),10});
}

bool UnitWeapon::IsBlacklisted(const Entity* target) const {
    for (auto& item:mBlackList)
        if (item.mEntity.Get()==target) return true;
    return false;
}

void UnitWeapon::UpdateBlacklist() {
    for (auto it=mBlackList.begin();it!=mBlackList.end();) {
        it->mTicks=int(unsigned(it->mTicks)-1u);
        auto* target=it->mEntity.Get();
        if (!target || draw::CompareVectorBytes(target->mVariable.mTransform28.position,
                                                 target->mVariable.mTransform44.position) ||
            it->mTicks<=0)
            it=mBlackList.erase(it);
        else ++it;
    }
}

namespace {
using namespace gpg;
void Load(ReadArchive* a,void* object,int,RRef*) {                              // 0x7e81c0
    auto& item=*static_cast<SBlackListInfo*>(object);
    RRef owner{};
    a->Read(RTYPE_Of<WeakPtr<Entity>>(),&item.mEntity,&owner);
    a->ReadInt(&item.mTicks);
}
void Save(WriteArchive* a,void* object,int,RRef*) {                             // 0x7e8220
    auto& item=*static_cast<SBlackListInfo*>(object);
    RRef owner{};
    a->Write(RTYPE_Of<WeakPtr<Entity>>(),&item.mEntity,&owner);
    a->WriteInt(item.mTicks);
}
} // namespace

void BLACKLIST_RegisterReflection() {
    Entity::RegisterReflection();
    static BlueprintType<SBlackListInfo> type("SBlackListInfo",".?AUSBlackListInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<SBlackListInfo> fields(Load,Save);
    RTYPE_RegisterVector<SBlackListInfo>(
        ".?AV?$vector@USBlackListInfo@Moho@@V?$allocator@USBlackListInfo@Moho@@@std@@@std@@");
}
} // namespace Moho
