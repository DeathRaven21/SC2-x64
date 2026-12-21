#include "EntitySet.h"
#include "Unit.h"
#include "BlueprintType.h"
#include "gpg/RFastVectorType.h"
#include "gpg/RVectorType.h"

namespace gpg {
// 0x813cf0 preregisters each nested set. A temporary moved after Load would
// leave that archive entry pointing at expired storage. Read each set at its
// final address and swap the vector only after the last element.
template<> void RVectorType<Moho::UnitSet>::Load(ReadArchive* a,void* p,int,RRef*) {
    unsigned count=0;
    a->ReadUInt(&count);
    Vector data(count);
    for (auto& set:data) {
        RRef owner{};
        a->Read(RTYPE_Of<Moho::UnitSet>(),&set,&owner);
    }
    data.swap(*static_cast<Vector*>(p));
}
} // namespace gpg

namespace Moho {
namespace {
using namespace gpg;

// Register the set object before the pointers. Entity collections refer to
// these objects separately from their containing command or army.
void LoadBase(ReadArchive* a,void* p,int,RRef*) {                             // 0x782cd0
    auto* set=static_cast<EntitySetBase*>(p);
    a->PreRegister(REF_MakeDynamic(set));
    RRef owner{};
    a->Read(RTYPE_Of<fastvector<Entity*>>(),&set->mMembers,&owner);
}
void SaveBase(WriteArchive* a,void* p,int,RRef*) {                            // 0x782d50
    auto* set=static_cast<EntitySetBase*>(p);
    a->PreRegisterOwned(REF_MakeDynamic(set));
    RRef owner{};
    a->Write(RTYPE_Of<fastvector<Entity*>>(),&set->mMembers,&owner);
}

template<class Derived,class Base>
void RegisterSet(const char* name,const char* descriptor) {
    static BlueprintType<Derived> type(name,descriptor,
        [](BlueprintType<Derived>& t) { t.template Base<Base>(); });
    static SerSaveLoadHelper<Derived> fields(
        [](ReadArchive* a,void* p,int,RRef*) {
            RRef owner{};
            a->Read(RTYPE_Of<Base>(),static_cast<Base*>(static_cast<Derived*>(p)),&owner);
        },
        [](WriteArchive* a,void* p,int,RRef*) {
            RRef owner{};
            a->Write(RTYPE_Of<Base>(),static_cast<Base*>(static_cast<Derived*>(p)),&owner);
        });
}
} // namespace

void ENTITYSET_RegisterReflection() {
    Unit::RegisterReflection();
    RPointerType<Entity>::Get();                                               // 0x764310
    RTYPE_RegisterFastVector<Entity*>(".?AV?$fastvector@PAVEntity@Moho@@@gpg@@");
    static BlueprintType<EntitySetBase> base("EntitySetBase",".?AVEntitySetBase@Moho@@",nullptr);
    static SerSaveLoadHelper<EntitySetBase> fields(LoadBase,SaveBase);
    RegisterSet<EntitySet,EntitySetBase>("EntitySet",".?AV?$EntitySetTemplate@VEntity@Moho@@@Moho@@");
    RegisterSet<WeakEntitySet,EntitySet>("WeakEntitySet",".?AV?$WeakEntitySetTemplate@VEntity@Moho@@@Moho@@");
    RegisterSet<UnitSet,EntitySetBase>("UnitSet",".?AV?$EntitySetTemplate@VUnit@Moho@@@Moho@@");
    RegisterSet<WeakUnitSet,UnitSet>("WeakUnitSet",".?AV?$WeakEntitySetTemplate@VUnit@Moho@@@Moho@@");
    RTYPE_RegisterVector<UnitSet>(".?AV?$vector@V?$EntitySetTemplate@VUnit@Moho@@@Moho@@"
                                  "V?$allocator@V?$EntitySetTemplate@VUnit@Moho@@@Moho@@@std@@@std@@");
}
} // namespace Moho
