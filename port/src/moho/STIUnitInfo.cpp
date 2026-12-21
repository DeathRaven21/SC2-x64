#include "STIUnitInfo.h"
#include "BlueprintType.h"
#include "CommandTask.h"
#include "../gpg/FloatMath.h"
#include "gpg/Archive.h"

namespace Moho {

UnitWeaponInfo::UnitWeaponInfo(const UnitWeaponInfo& v) { *this=v; }
UnitWeaponInfo& UnitWeaponInfo::operator=(const UnitWeaponInfo& v) {
    mUnknown00=v.mUnknown00;
    mUnknown28=v.mUnknown28;
    mLayer=v.mLayer;
    for (int i=0;i<5;++i) mTargetRestrictByLayer[i]=v.mTargetRestrictByLayer[i];
    mUnknown120=gpg::LoadX87(v.mUnknown120);
    mUnknown124=gpg::LoadX87(v.mUnknown124);
    mUnknown128=gpg::LoadX87(v.mUnknown128);
    mUnknown12C=v.mUnknown12C;
    return *this;
}

namespace {
using namespace gpg;

void Load(ReadArchive* a,UnitWeaponInfo& v) {                                 // 0x617510
    RRef first{},second{},layer{};
    auto* category=RTYPE_Of<EntityCategory>();
    a->Read(category,&v.mUnknown00,&first);
    a->Read(category,&v.mUnknown28,&second);
    a->Read(RTYPE_Of<ELayer>(),&v.mLayer,&layer);
    for (auto& c:v.mTargetRestrictByLayer) {
        RRef owner{};
        a->Read(category,&c,&owner);
    }
    a->ReadFloat(&v.mUnknown120);
    a->ReadFloat(&v.mUnknown124);
    a->ReadFloat(&v.mUnknown128);
    a->ReadBool(&v.mUnknown12C);
}
void Save(WriteArchive* a,UnitWeaponInfo& v) {                                // 0x617690
    RRef first{},second{},layer{};
    auto* category=RTYPE_Of<EntityCategory>();
    a->Write(category,&v.mUnknown00,&first);
    a->Write(category,&v.mUnknown28,&second);
    a->Write(RTYPE_Of<ELayer>(),&v.mLayer,&layer);
    for (auto& c:v.mTargetRestrictByLayer) {
        RRef owner{};
        a->Write(category,&c,&owner);
    }
    a->WriteFloat(LoadX87(v.mUnknown120));
    a->WriteFloat(LoadX87(v.mUnknown124));
    a->WriteFloat(LoadX87(v.mUnknown128));
    a->WriteBool(v.mUnknown12C);
}

void Define(BlueprintType<UnitAbilityInfo>& t) {                             // 0x615150, 0x617820
    t.Copyable(); // 0x61a3d0, 0x617330, 0x617470
    t.Base<STIAbilityInfo>();
}
void Load(ReadArchive* a,UnitAbilityInfo& v) {                                // 0x61aa60
    RRef base{},command{};
    a->Read(RTYPE_Of<STIAbilityInfo>(),static_cast<STIAbilityInfo*>(&v),&base);
    ReadCommandTaskPointer(*a,v.mCommandTask,&command);
}
void Save(WriteArchive* a,UnitAbilityInfo& v) {                               // 0x61aac0
    RRef base{},command{};
    a->Write(RTYPE_Of<STIAbilityInfo>(),static_cast<STIAbilityInfo*>(&v),&base);
    WriteCommandTaskPointer(*a,v.mCommandTask,&command);
}

void Load(ReadArchive* a,UnitUpgrade& v) {                                    // 0x615470
    a->ReadBool(&v.mUnknown00);
    a->ReadString(&v.mName);
}
void Save(WriteArchive* a,UnitUpgrade& v) {                                   // 0x6154a0
    a->WriteBool(v.mUnknown00);
    a->WriteString(v.mName);
}

template<class T> void Record(const char* name,const char* descriptor,
                              void (*define)(BlueprintType<T>&)=nullptr) {
    static BlueprintType<T> type(name,descriptor,define);
    static SerSaveLoadHelper<T> serializer(
        [](ReadArchive* a,void* p,int,RRef*) { Load(a,*static_cast<T*>(p)); },
        [](WriteArchive* a,void* p,int,RRef*) { Save(a,*static_cast<T*>(p)); });
}
} // namespace

void STI_RegisterUnitInfo() {
    ENTITYCATEGORY_RegisterReflection();
    ABILITYINFO_RegisterReflection();
    COMMANDTASK_RegisterTypes();
    Record<UnitWeaponInfo>("UnitWeaponInfo",".?AUUnitWeaponInfo@Moho@@");
    Record<UnitAbilityInfo>("UnitAbilityInfo",".?AUUnitAbilityInfo@Moho@@",Define);
    Record<UnitUpgrade>("UnitUpgrade",".?AUUnitUpgrade@Moho@@");
}
} // namespace Moho
