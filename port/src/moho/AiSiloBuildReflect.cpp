#include "AiSiloBuild.h"
#include "BlueprintType.h"
#include "CommandActionReflect.h"
#include "RWeakPtrType.h"
#include "SerializedEnum.h"
#include "Unit.h"
#include "UnitWeapon.h"
#include "../gpg/FloatMath.h"
#include "gpg/RListType.h"

namespace Moho {
namespace {
using namespace gpg;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {              // 0x68e0d0, 0x68e0e0
    out->SetUnowned(REF_MakeDynamic(new CAiSiloBuildImpl),0);
}
void Destroy(void* p) { delete static_cast<CAiSiloBuildImpl*>(p); }            // 0x68efe0

void ReadInfo(ReadArchive* a,void* p,int,RRef*) {                              // 0x68d7a0, 0x68ecb0
    auto& entry=*static_cast<SSiloBuildInfo*>(p);
    RRef owner{};
    ReadUnitWeapon(*a,entry.weapon,&owner);
    a->ReadInt(&entry.ammo);
    a->ReadInt(&entry.capacity);
}
void WriteInfo(WriteArchive* a,void* p,int,RRef*) {                            // 0x68d7f0, 0x68ed00
    auto& entry=*static_cast<SSiloBuildInfo*>(p);
    RRef owner{};
    WriteUnitWeapon(*a,entry.weapon,&owner);
    a->WriteInt(entry.ammo);
    a->WriteInt(entry.capacity);
}

template<class A,class T> void Field(A& a,T& value) {
    RRef owner{};
    if constexpr (std::is_same_v<A,ReadArchive>) a.Read(RTYPE_Of<T>(),&value,&owner);
    else a.Write(RTYPE_Of<T>(),&value,&owner);
}

template<class A> void Silo(A* a,void* p,int,RRef*) {                         // 0x68f690, 0x68f840
    auto& silo=*static_cast<CAiSiloBuildImpl*>(p);
    RRef owner{};
    if constexpr (std::is_same_v<A,ReadArchive>)
        silo.mUnit=RWeakPtrType<Unit>::ReadTarget(a,&owner);
    else RWeakPtrType<Unit>::WriteTarget(a,silo.mUnit,&owner);
    for (auto& entry:silo.mInfo) Field(*a,entry);
    Field(*a,silo.mQueue);
    Field(*a,silo.mStage);
    if constexpr (std::is_same_v<A,ReadArchive>) a->ReadFloat(&silo.mIncrement);
    else a->WriteFloat(LoadX87(silo.mIncrement));
}
} // namespace

void SILO_RegisterReflection() {
    Unit::RegisterReflection();
    UnitWeapon::RegisterReflection();
    SIM_RegisterEnums();
    static BlueprintType<IAiSiloBuild> base("IAiSiloBuild",".?AVIAiSiloBuild@Moho@@",nullptr);
    detail::RegisterSerializedEnum<ESiloBuildStage>("ESiloBuildStage",".?AW4ESiloBuildStage@Moho@@");
    static BlueprintType<SSiloBuildInfo> info("SSiloBuildInfo",".?AUSSiloBuildInfo@Moho@@",nullptr);
    static SerSaveLoadHelper<SSiloBuildInfo> infoFields(ReadInfo,WriteInfo);
    static BlueprintType<CAiSiloBuildImpl> silo("CAiSiloBuildImpl",".?AVCAiSiloBuildImpl@Moho@@",
        [](auto& t) { t.template Base<IAiSiloBuild>(); });
    static SerConstructHelper<CAiSiloBuildImpl> restore(Construct,Destroy);
    static SerSaveLoadHelper<CAiSiloBuildImpl> fields(Silo<ReadArchive>,Silo<WriteArchive>);
    RTYPE_RegisterList<ESiloType>(".?AV?$list@W4ESiloType@Moho@@V?$allocator@W4ESiloType@Moho@@@std@@@std@@");
}
} // namespace Moho
