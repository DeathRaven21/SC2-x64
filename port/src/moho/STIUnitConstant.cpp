#include "STIUnitConstant.h"
#include "BlueprintType.h"
#include "StatReflect.h"
#include "UnitBlueprint.h"
#include "../gpg/FloatMath.h"
#include "gpg/RSharedPointerType.h"

namespace Moho {

UnitAttributes::UnitAttributes(const UnitAttributes& v)                        // 0x61f130
{
    *this=v;
}
UnitAttributes& UnitAttributes::operator=(const UnitAttributes& v) {
    mBlueprint=v.mBlueprint;
    mCategory=v.mCategory;
    for (std::size_t i=0;i<mValues.size();++i) mValues[i]=gpg::LoadX87(v.mValues[i]);
    mUnknownA4=v.mUnknownA4;
    mCommandCaps=v.mCommandCaps;
    mToggleCaps=v.mToggleCaps;
    mFireState=v.mFireState;
    mUnknownB4=v.mUnknownB4;
    mUnknownB5=v.mUnknownB5;
    mUnknownB6=v.mUnknownB6;
    return *this;
}

namespace {
using namespace gpg;

// The three floats at +0x84 are serialized immediately after +0x64.
constexpr unsigned order[]={0,1,2,3,4,5,6,7,8,9,10,11,12,13,21,22,23,14,15,16,17,18,19,20,24,25,26,27,28};

void LoadAttributes(ReadArchive* a,void* p,int,RRef*) {                        // 0x6178e0
    auto& v=*static_cast<UnitAttributes*>(p);
    RRef bp{},category{},command{},toggle{},fire{};
    auto* info=a->ReadPointer(&bp);                                           // 0x61ab50
    v.mBlueprint=info->mObj ? static_cast<RUnitBlueprint*>(
        REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<RUnitBlueprint>()).mObj) : nullptr;
    a->Read(RTYPE_Of<EntityCategory>(),&v.mCategory,&category);
    for (unsigned i:order) a->ReadFloat(&v.mValues[i]);
    a->ReadInt(&v.mUnknownA4);
    a->Read(RTYPE_Of<ERuleBPUnitCommandCaps>(),&v.mCommandCaps,&command);
    a->Read(RTYPE_Of<ERuleBPUnitToggleCaps>(),&v.mToggleCaps,&toggle);
    a->Read(RTYPE_Of<EFireState>(),&v.mFireState,&fire);
    a->ReadBool(&v.mUnknownB4);
    a->ReadBool(&v.mUnknownB5);
    a->ReadBool(&v.mUnknownB6);
}
void SaveAttributes(WriteArchive* a,void* p,int,RRef*) {                       // 0x617bb0
    auto& v=*static_cast<UnitAttributes*>(p);
    RRef bp{},category{},command{},toggle{},fire{};
    a->WritePointer(REF_MakeDynamic(v.mBlueprint),kTrackUnowned,&bp);
    a->Write(RTYPE_Of<EntityCategory>(),&v.mCategory,&category);
    for (unsigned i:order) a->WriteFloat(LoadX87(v.mValues[i]));
    a->WriteInt(v.mUnknownA4);
    a->Write(RTYPE_Of<ERuleBPUnitCommandCaps>(),&v.mCommandCaps,&command);
    a->Write(RTYPE_Of<ERuleBPUnitToggleCaps>(),&v.mToggleCaps,&toggle);
    a->Write(RTYPE_Of<EFireState>(),&v.mFireState,&fire);
    a->WriteBool(v.mUnknownB4);
    a->WriteBool(v.mUnknownB5);
    a->WriteBool(v.mUnknownB6);
}

void LoadConstant(ReadArchive* a,void* p,int,RRef*) {                          // 0x617f10
    auto& v=*static_cast<SSTIUnitConstantData*>(p);
    a->ReadBool(&v.mUnknown00);
    RRef owner{};
    SER_ReadShared(*a,v.mStats,&owner);                                         // 0x61abe0
    a->ReadBool(&v.mUnknown0C);
    for (float& f:v.mValues) a->ReadFloat(&f);
    a->ReadBool(&v.mUnknown1C);
}
void SaveConstant(WriteArchive* a,void* p,int,RRef*) {                         // 0x617f90
    auto& v=*static_cast<SSTIUnitConstantData*>(p);
    a->WriteBool(v.mUnknown00);
    RRef owner{};
    SER_WriteShared(*a,v.mStats,&owner);
    a->WriteBool(v.mUnknown0C);
    for (float f:v.mValues) a->WriteFloat(LoadX87(f));
    a->WriteBool(v.mUnknown1C);
}
} // namespace

void STI_RegisterUnitConstants() {
    UNIT_RegisterBlueprintReflection();
    ENTITYCATEGORY_RegisterReflection();
    STATS_RegisterReflection();
    static BlueprintType<UnitAttributes> attrs("UnitAttributes",".?AUUnitAttributes@Moho@@",nullptr);
    static SerSaveLoadHelper<UnitAttributes> attrSerializer(LoadAttributes,SaveAttributes);
    static BlueprintType<SSTIUnitConstantData> data("SSTIUnitConstantData",".?AUSSTIUnitConstantData@Moho@@",
        [](BlueprintType<SSTIUnitConstantData>& t) { t.mVersion=1; });
    static SerSaveLoadHelper<SSTIUnitConstantData> dataSerializer(LoadConstant,SaveConstant);
}
} // namespace Moho
