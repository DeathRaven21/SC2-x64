#include "ArmyVariableData.h"
#include "BlueprintType.h"
#include "gpg/Archive.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;

template<class T> void ReadField(ReadArchive* a,T& field) {
    RRef owner{};
    a->Read(RTYPE_Of<T>(),&field,&owner);
}

template<class T> void WriteField(WriteArchive* a,T& field) {
    RRef owner{};
    a->Write(RTYPE_Of<T>(),&field,&owner);
}

void LoadVariable(ReadArchive* a,void* p,int version,RRef*) {                  // 0x5fee00, 0x600340
    auto& v=*static_cast<SSTIArmyVariableData*>(p);
    ReadField(a,v.mEconomy);
    a->ReadBool(&v.mUnknown54);
    for (auto& set:v.mSets) ReadField(a,set);
    a->ReadBool(&v.mUnknownB8);
    ReadField(a,v.mSetC0);
    a->ReadUInt(&v.mPlayerColor);
    a->ReadUInt(&v.mPlayerColor2);
    a->ReadUInt(&v.mArmyColor);
    a->ReadString(&v.mPersonality);
    a->ReadInt(&v.mFaction);
    a->ReadBool(&v.mUnknown10C);
    a->ReadBool(&v.mUnknown10F);
    // Older saves retain whatever was in the omitted fields before loading.
    if (version>0) ReadField(a,v.mCategories[0]);
    if (version>1) a->ReadBool(&v.mUnknown10D);
    if (version>2) a->ReadBool(&v.mUnknown10E);
    ReadField(a,v.mCategories[1]);
    a->ReadBool(&v.mUnknown160);
    ReadField(a,v.mPoint164);
    a->ReadInt(&v.mUnknown16C);
    a->ReadFloat(&v.mUnknown170);
    ReadField(a,v.mPoint174);
    for (auto& x:v.mValues17C) a->ReadFloat(&x);
    ReadField<managed_fastvector<ArmyAbilityInfo>>(a,v.mAbilities);
}

void SaveVariable(WriteArchive* a,void* p,int version,RRef*) {                 // 0x5fee20, 0x600690
    auto& v=*static_cast<SSTIArmyVariableData*>(p);
    WriteField(a,v.mEconomy);
    a->WriteBool(v.mUnknown54);
    for (auto& set:v.mSets) WriteField(a,set);
    a->WriteBool(v.mUnknownB8);
    WriteField(a,v.mSetC0);
    a->WriteUInt(v.mPlayerColor);
    a->WriteUInt(v.mPlayerColor2);
    a->WriteUInt(v.mArmyColor);
    a->WriteString(v.mPersonality);
    a->WriteInt(v.mFaction);
    a->WriteBool(v.mUnknown10C);
    a->WriteBool(v.mUnknown10F);
    if (version>0) WriteField(a,v.mCategories[0]);
    if (version>1) a->WriteBool(v.mUnknown10D);
    if (version>2) a->WriteBool(v.mUnknown10E);
    WriteField(a,v.mCategories[1]);
    a->WriteBool(v.mUnknown160);
    WriteField(a,v.mPoint164);
    a->WriteInt(v.mUnknown16C);
    a->WriteFloat(LoadX87(v.mUnknown170));
    WriteField(a,v.mPoint174);
    for (float x:v.mValues17C) a->WriteFloat(LoadX87(x));
    WriteField<managed_fastvector<ArmyAbilityInfo>>(a,v.mAbilities);
}

void LoadArmy(ReadArchive* a,void* p,int,RRef*) {                              // 0x5ff000, 0x600a30
    auto& army=*static_cast<IArmy*>(p);
    ReadField(a,army.mConstant);
    ReadField(a,army.mVariable);
}
void SaveArmy(WriteArchive* a,void* p,int,RRef*) {                             // 0x5ff010, 0x600ab0
    auto& army=*static_cast<IArmy*>(p);
    WriteField(a,army.mConstant);
    WriteField(a,army.mVariable);
}

} // namespace

// 0x6203e0 bulk-copies the 21 economy words. Later floats take a round
// trip through x87, so a signaling NaN is quieted in those fields only.
SSTIArmyVariableData::SSTIArmyVariableData(const SSTIArmyVariableData& v)
    : mEconomy(v.mEconomy),mUnknown54(v.mUnknown54),mSets{v.mSets[0],v.mSets[1],v.mSets[2]},
      mUnknownB8(v.mUnknownB8),mSetC0(v.mSetC0),mPlayerColor(v.mPlayerColor),
      mPlayerColor2(v.mPlayerColor2),mArmyColor(v.mArmyColor),mPersonality(v.mPersonality),
      mFaction(v.mFaction),mUnknown10C(v.mUnknown10C),mUnknown10D(v.mUnknown10D),
      mUnknown10E(v.mUnknown10E),mUnknown10F(v.mUnknown10F),
      mCategories{v.mCategories[0],v.mCategories[1]},mUnknown160(v.mUnknown160),
      mPoint164{LoadX87(v.mPoint164.x),LoadX87(v.mPoint164.y)},mUnknown16C(v.mUnknown16C),
      mUnknown170(LoadX87(v.mUnknown170)),mPoint174{LoadX87(v.mPoint174.x),LoadX87(v.mPoint174.y)},
      mAbilities(v.mAbilities) {
    for (unsigned k=0;k<4;++k) mValues17C[k]=LoadX87(v.mValues17C[k]);
}

SSTIArmyVariableData& SSTIArmyVariableData::operator=(const SSTIArmyVariableData& v) {
    // 0x80ec20 copies the economy block as words and assigns the later
    // floats through x87, including when a frame reuses existing storage.
    mEconomy=v.mEconomy;
    mUnknown54=v.mUnknown54;
    for (unsigned k=0;k<3;++k) mSets[k]=v.mSets[k];
    mUnknownB8=v.mUnknownB8;
    mSetC0=v.mSetC0;
    mPlayerColor=v.mPlayerColor;
    mPlayerColor2=v.mPlayerColor2;
    mArmyColor=v.mArmyColor;
    mPersonality=v.mPersonality;
    mFaction=v.mFaction;
    mUnknown10C=v.mUnknown10C;
    mUnknown10D=v.mUnknown10D;
    mUnknown10E=v.mUnknown10E;
    mUnknown10F=v.mUnknown10F;
    for (unsigned k=0;k<2;++k) mCategories[k]=v.mCategories[k];
    mUnknown160=v.mUnknown160;
    mPoint164={LoadX87(v.mPoint164.x),LoadX87(v.mPoint164.y)};
    mUnknown16C=v.mUnknown16C;
    mUnknown170=LoadX87(v.mUnknown170);
    mPoint174={LoadX87(v.mPoint174.x),LoadX87(v.mPoint174.y)};
    for (unsigned k=0;k<4;++k) mValues17C[k]=LoadX87(v.mValues17C[k]);
    mAbilities=v.mAbilities;
    return *this;
}

void ARMY_RegisterReflection() {
    ARMY_RegisterConstants();
    ARMY_RegisterAbilityInfo();
    MATH_RegisterReflection();
    ECON_RegisterReflection();
    ENTITYCATEGORY_RegisterReflection();
    static BlueprintType<SSTIArmyVariableData> variable("SSTIArmyVariableData",
        ".?AUSSTIArmyVariableData@Moho@@",[](auto& t){ t.mVersion=3; });
    static SerSaveLoadHelper<SSTIArmyVariableData> fields(LoadVariable,SaveVariable);
    static BlueprintType<IArmy> army("IArmy",".?AVIArmy@Moho@@",nullptr);
    static SerSaveLoadHelper<IArmy> serializer(LoadArmy,SaveArmy);
}

} // namespace Moho
