#include "AiBudgetArchive.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"

namespace gpg {
// Both keys are reflected enums. The values are raw single-precision
// numbers or borrowed pointers, depending on the collection.
template<> void RMapType<Moho::ESkirmishResourceType,float>::Load(          // 0x9584b0
    ReadArchive* a,void* p,int,RRef* owner) {
    auto& map=*static_cast<Map*>(p);
    unsigned count=0;
    a->ReadUInt(&count);
    map.clear();
    for (unsigned i=0;i<count;++i) {
        Moho::ESkirmishResourceType key{};
        float value;
        a->Read(RTYPE_Of<decltype(key)>(),&key,owner);
        a->ReadFloat(&value);
        map.emplace(key,value);
    }
}
template<> void RMapType<Moho::ESkirmishResourceType,float>::Save(          // 0x9585c0
    WriteArchive* a,void* p,int,RRef* owner) {
    auto& map=*static_cast<Map*>(p);
    a->WriteUInt(unsigned(map.size()));
    for (auto& pair:map) {
        auto key=pair.first;
        a->Write(RTYPE_Of<decltype(key)>(),&key,owner);
        a->WriteFloat(LoadX87(pair.second));
    }
}

template<> void RMapType<Moho::EEconResource,Moho::AiResourceTypeManager*>::Load( // 0x958690
    ReadArchive* a,void* p,int,RRef* owner) {
    auto& map=*static_cast<Map*>(p);
    unsigned count=0;
    a->ReadUInt(&count);
    map.clear();
    for (unsigned i=0;i<count;++i) {
        Moho::EEconResource key{};
        a->Read(RTYPE_Of<decltype(key)>(),&key,owner);
        auto* ref=a->ReadPointer(owner);
        auto* value=ref->mObj ? static_cast<Moho::AiResourceTypeManager*>(
            REF_UpcastStatic({ref->mObj,ref->mType},RTYPE_Of<Moho::AiResourceTypeManager>()).mObj) : nullptr;
        map.emplace(key,value);
    }
}
template<> void RMapType<Moho::EEconResource,Moho::AiResourceTypeManager*>::Save( // 0x9587e0
    WriteArchive* a,void* p,int,RRef* owner) {
    auto& map=*static_cast<Map*>(p);
    a->WriteUInt(unsigned(map.size()));
    for (auto& pair:map) {
        auto key=pair.first;
        a->Write(RTYPE_Of<decltype(key)>(),&key,owner);
        a->WritePointer(REF_MakeDynamic(pair.second),kTrackUnowned,owner);
    }
}
} // namespace gpg

namespace Moho {
namespace {
using namespace gpg;
using namespace archive_fields;
using Budget=AiResourceTypeManager;
using Reservation=AiResourceReservation;

void Construct(ReadArchive*,int,RRef*,SerConstructResult* out) {             // 0x953210
    out->SetUnowned(REF_MakeDynamic(new Budget),0);
}
template<class Archive> void BudgetFields(Archive* a,void* p,int,RRef*) {     // 0x95c8b0, 0x95c9b0
    auto& b=*static_cast<Budget*>(p);
    Field(*a,b.mType);
    Field(*a,b.mStored);
    Field(*a,b.mPercent);
    Field(*a,b.mCaps);
    Value(*a,b.mDemand);
    Value(*a,b.mProduction);
}
template<class Archive> void ReservationFields(Archive* a,void* p,int,RRef*) { // 0x95d000, 0x95d080
    auto& r=*static_cast<Reservation*>(p);
    Field(*a,r.mType);
    Value(*a,r.mMassSlush);
    Value(*a,r.mMass);
    Value(*a,r.mEnergySlush);
    Value(*a,r.mEnergy);
}
} // namespace

void STRATEGY_RegisterBudgets() {
    SKIRMISH_RegisterEnums();
    ECON_RegisterReflection();
    static BlueprintType<Budget> budget("AiResourceTypeManager",              // 0x953030
        ".?AUAiResourceTypeManager@Moho@@",[](auto& t){ t.mVersion=1; });
    static SerConstructHelper<Budget> create(Construct,[](void* p){ delete static_cast<Budget*>(p); });
    static SerSaveLoadHelper<Budget> data(BudgetFields<ReadArchive>,BudgetFields<WriteArchive>);
    static BlueprintType<Reservation> reservation("AiResourceReservation",    // 0x9566b0
        ".?AUAiResourceReservation@Moho@@",[](auto& t){ t.Defaults(); t.mVersion=1; });
    static SerSaveLoadHelper<Reservation> reserved(ReservationFields<ReadArchive>,ReservationFields<WriteArchive>);
    RPointerType<Budget>::Get();                                             // 0x958d00
    static RMapType<ESkirmishResourceType,float> values(                       // 0x95be90
        ".?AV?$map@W4ESkirmishResourceType@Moho@@MU?$less@W4ESkirmishResourceType@Moho@@@std@@"
        "V?$allocator@U?$pair@$$CBW4ESkirmishResourceType@Moho@@M@std@@@4@@std@@");
    static RMapType<EEconResource,Budget*> references(                         // 0x95bef0
        ".?AV?$map@W4EEconResource@Moho@@PAUAiResourceTypeManager@2@U?$less@W4EEconResource@Moho@@@std@@"
        "V?$allocator@U?$pair@$$CBW4EEconResource@Moho@@PAUAiResourceTypeManager@2@@std@@@5@@std@@");
}
} // namespace Moho
