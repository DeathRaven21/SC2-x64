#include "Unit.h"
#include "BlueprintType.h"
#include "RWeakPtrType.h"

namespace Moho {
namespace {
template<class T,class M>
int Offset(T& sample,M* field) {
    return int(reinterpret_cast<std::uintptr_t>(field)-reinterpret_cast<std::uintptr_t>(&sample));
}
template<class T,class B>
void RegisterBase(BlueprintType<T>& t,T& sample,B* ptr) {
    auto* base=gpg::RTYPE_Of<B>();
    t.AddBase({base->GetName(),base,Offset(sample,ptr)});
}
void DescribeEntity(BlueprintType<Entity>& t) {                               // 0x75cca0
    Entity sample;
    RegisterBase(t,sample,static_cast<CScriptObject*>(&sample));              // 0x7664e0
    RegisterBase(t,sample,static_cast<CTask*>(&sample));                      // 0x766540
    t.Field<VTransform>("PendingCoords",Offset(sample,&sample.mPendingCoords),
                        "Pending position and orientation",1);                 // 0x7665a0
}
void DescribeUnit(BlueprintType<Unit>& t) {                                   // 0x7a1780
    Unit sample;
    RegisterBase(t,sample,static_cast<Entity*>(&sample));                     // 0x7a6d10
    t.mVersion=2;
    RegisterBase(t,sample,static_cast<IUnit*>(&sample));                      // 0x7a6d70
}
} // namespace

void Entity::RegisterReflection() {
    CScriptObject::RegisterReflection();
    TASK_RegisterReflection();
    TRANSFORM_RegisterReflection();
    static BlueprintType<Entity> type("Entity",".?AVEntity@Moho@@",DescribeEntity);
    static RWeakPtrType<Entity> weak(".?AV?$WeakPtr@VEntity@Moho@@@Moho@@");
}

void Unit::RegisterReflection() {
    Entity::RegisterReflection();
    IUNIT_RegisterReflection();
    static BlueprintType<Unit> type("Unit",".?AVUnit@Moho@@",DescribeUnit);
    static RWeakPtrType<Unit> weak(".?AV?$WeakPtr@VUnit@Moho@@@Moho@@");
}

gpg::RType* Entity::GetClass() const { return gpg::RTYPE_Of<Entity>(); }
gpg::RRef Entity::GetDerivedObjectRef() { return {this,GetClass()}; }
gpg::RType* Unit::GetClass() const { return gpg::RTYPE_Of<Unit>(); }
gpg::RRef Unit::GetDerivedObjectRef() { return {this,GetClass()}; }
} // namespace Moho
