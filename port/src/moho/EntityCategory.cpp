#include "EntityCategory.h"
#include "BlueprintType.h"
#include "GameRules.h"
#include <memory>

namespace Moho {
namespace {
// 0x590a00. The unused word after mFirstWord is not part of the value.
void Assign(BVIntSet& dst,const BVIntSet& src) {
    dst.mFirstWord=src.mFirstWord;
    dst.mWords=src.mWords;
}

// The three BVIntSet builders construct their result in uninitialized storage.
// As in the x86 callers, copy the words into a fresh inline-capable vector.
using Builder=void(*)(BVIntSet*,const BVIntSet&,const BVIntSet&);
EntityCategory Combine(const EntityCategory& a,const EntityCategory& b,Builder build) {
    EntityCategory result;
    result.mHelper=a.mHelper;
    alignas(BVIntSet) unsigned char storage[sizeof(BVIntSet)];
    auto* tmp=reinterpret_cast<BVIntSet*>(storage);
    build(tmp,a.mSet,b.mSet);
    auto destroy=[](BVIntSet* p) { p->~BVIntSet(); };
    std::unique_ptr<BVIntSet,decltype(destroy)> holder(std::launder(tmp),destroy);
    Assign(result.mSet,*holder);
    return result;
}
} // namespace

EntityCategory& EntityCategory::operator=(const EntityCategory& src) {
    mHelper=src.mHelper;
    Assign(mSet,src.mSet);
    return *this;
}

EntityCategory::InsertResult EntityCategory::Add(const RBlueprint& bp) {
    auto inserted=mSet.Add(unsigned(bp.mBlueprintOrdinal));
    return {{mHelper,inserted.mIt},inserted.mInserted};
}
EntityCategory& EntityCategory::operator-=(const EntityCategory& other) {
    mSet.Subtract(other.mSet);
    return *this;
}
EntityCategory& EntityCategory::operator*=(const EntityCategory& other) {
    mSet.IntersectWith(other.mSet);
    return *this;
}
EntityCategory EntityCategory::operator+(const EntityCategory& b) const {
    return Combine(*this,b,BVIntSet::Union);
}
EntityCategory EntityCategory::operator-(const EntityCategory& b) const {
    return Combine(*this,b,BVIntSet::Difference);
}
EntityCategory EntityCategory::operator*(const EntityCategory& b) const {
    return Combine(*this,b,BVIntSet::Intersection);
}

namespace {
using namespace gpg;

void LoadHelper(ReadArchive* a,void* p,int,RRef*) {                             // 0x5b7950
    RRef owner{};
    static_cast<EntityCategoryHelper*>(p)->mRules=ReadGameRules(*a,&owner);
}
void SaveHelper(WriteArchive* a,void* p,int,RRef*) {                            // 0x5b7980
    RRef owner{};
    WriteGameRules(*a,static_cast<EntityCategoryHelper*>(p)->mRules,&owner);
}
void Load(ReadArchive* a,void* p,int,RRef* owner) {                             // 0x6073b0
    auto& c=*static_cast<EntityCategory*>(p);
    a->Read(RTYPE_Of<EntityCategoryHelper>(),&c.mHelper,owner);
    RRef setOwner{};
    a->Read(RTYPE_Of<BVIntSet>(),&c.mSet,&setOwner);
}
void Save(WriteArchive* a,void* p,int,RRef* owner) {                            // 0x607330
    auto& c=*static_cast<EntityCategory*>(p);
    a->Write(RTYPE_Of<EntityCategoryHelper>(),&c.mHelper,owner);
    RRef setOwner{};
    a->Write(RTYPE_Of<BVIntSet>(),&c.mSet,&setOwner);
}
void Define(BlueprintType<EntityCategory>& type) {                            // 0x6069e0
    type.Copyable(); // 0x6085e0, 0x607630, 0x607770
    type.mVersion=1;
    type.mSerLoad=Load;
    type.mSerSave=Save;
}
} // namespace

void ENTITYCATEGORY_RegisterReflection() {
    RegisterGameRules();
    BVINTSET_RegisterReflection();
    static BlueprintType<EntityCategoryHelper> helper(
        "EntityCategoryHelper",".?AUEntityCategoryHelper@Moho@@",nullptr);
    static SerSaveLoadHelper<EntityCategoryHelper> serializer(LoadHelper,SaveHelper);
    static BlueprintType<EntityCategory> type(
        "EntityCategory",".?AV?$BVSet@PBVRBlueprint@Moho@@UEntityCategoryHelper@2@@Moho@@",Define);
}
} // namespace Moho
