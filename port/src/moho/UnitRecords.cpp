#include "UnitRecords.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "Unit.h"
#include "UnitLifecycle.h"

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* result) {            // 0x795360
    result->SetUnowned(REF_MakeDynamic(new TrackedDamage(nullptr,0,0)),0);
}

// +0xc is serialized with the unsigned archive operation, even though
// damage attribution subtracts the restored value from a signed tick.
template<class Archive>
void Damage(Archive* a,void* object,int,RRef*) {                               // 0x7aa150/0x7aa1b0
    auto& d=*static_cast<TrackedDamage*>(object);
    Field<WeakPtr<Unit>>(*a,d.mSource);
    Value(*a,d.mAmount);
    if constexpr (std::is_same_v<Archive,ReadArchive>) {
        unsigned tick;
        a->ReadUInt(&tick);
        d.mTick=static_cast<int>(tick);
    } else a->WriteUInt(static_cast<unsigned>(d.mTick));
}

template<class Archive>
void Cache(Archive* a,void* object,int,RRef*) {                                // 0x7a5710/0x7a57d0
    auto& c=*static_cast<SInfoCache*>(object);
    TransferUnowned(*a,c.mFormation);
    Field<WeakPtr<IUnit>>(*a,c.mUnit);
    if constexpr (std::is_same_v<Archive,ReadArchive>) a->ReadUInt(&c.mUnknown898);
    else a->WriteUInt(c.mUnknown898);
    Value(*a,c.mUnknown89C);
    Value(*a,c.mGoalMargin);
    Value(*a,c.mUnknown8A4);
    Field(*a,c.mUnknown8A8);
}
} // namespace

void UNIT_RegisterRecords() {
    Unit::RegisterReflection();
    FORMATION_RegisterReflection();
    static BlueprintType<SInfoCache> cache("SInfoCache",".?AUSInfoCache@Moho@@",nullptr);
    static SerSaveLoadHelper<SInfoCache> cf(Cache<ReadArchive>,Cache<WriteArchive>);
    static BlueprintType<TrackedDamage> damage("SUnitTrackedDamage",".?AUSUnitTrackedDamage@Moho@@",nullptr);
    static SerConstructHelper<TrackedDamage> create(Construct,[](void* p){ delete static_cast<TrackedDamage*>(p); });
    static SerSaveLoadHelper<TrackedDamage> df(Damage<ReadArchive>,Damage<WriteArchive>);
}

// The +0x890 link and +0x8a0 margin are live navigation inputs. Map them
// to the reflected record for the duration of the transfer only.
void UNIT_TransferCache(ReadArchive& a,Unit& u) {
    SInfoCache c;
    Field(a,c);
    u.EnsureLifecycle().mInfoCache=c;
    u.mUnit890=c.mUnit;
    u.mGuardState->goalMargin=c.mGoalMargin;
}
void UNIT_TransferCache(WriteArchive& a,Unit& u) {
    SInfoCache c;
    if (u.mLifecycle) static_cast<UnitCacheFields&>(c)=u.mLifecycle->mInfoCache;
    c.mUnit=u.mUnit890;
    c.mGoalMargin=u.mGuardState->goalMargin;
    Field(a,c);
}

void UNIT_TransferTrackedDamage(ReadArchive& a,Unit& u) {                       // 0x7a1c60
    int n;
    a.ReadInt(&n);
    if (n<0) throw std::length_error("negative tracked damage count");
    u.mTrackedDamage.resize(static_cast<std::size_t>(n));
    for (auto& item:u.mTrackedDamage) TransferOwned(a,item);
}
void UNIT_TransferTrackedDamage(WriteArchive& a,Unit& u) {                      // 0x7a1bd0
    a.WriteInt(static_cast<int>(u.mTrackedDamage.size()));
    for (const auto& item:u.mTrackedDamage) TransferOwned(a,item);
}
} // namespace Moho
