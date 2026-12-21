#include "STIUnitVariable.h"
#include "AniPose.h"
#include "BlueprintType.h"
#include "../gpg/FloatMath.h"
#include "gpg/RSharedPointerType.h"

namespace Moho {

SSTIUnitVariableData::SSTIUnitVariableData(const SSTIUnitVariableData& v) {
    *this=v;
}
SSTIUnitVariableData& SSTIUnitVariableData::operator=(const SSTIUnitVariableData& v) {
    mUnknown00=v.mUnknown00;
    mUnknown04=v.mUnknown04;
    mUnknown18=v.mUnknown18;
    mUnknown1C=v.mUnknown1C;
    mUnknown20=v.mUnknown20;
    mJob=v.mJob;
    for (unsigned j=0;j<4;++j) mUnknown2C[j]=gpg::LoadX87(v.mUnknown2C[j]);
    mUnknown3C=v.mUnknown3C;
    mMovement=v.mMovement;
    mPathMove=v.mPathMove;
    mFlags68=v.mFlags68;
    mUnknown74=v.mUnknown74;
    mUnknown78=v.mUnknown78;
    mEconomy=v.mEconomy;
    mUnknownD4=v.mUnknownD4;
    mPoses=v.mPoses;
    mLocalIds=v.mLocalIds;
    mWeapons=v.mWeapons;
    mAbilities=v.mAbilities;
    mUpgrades=v.mUpgrades;
    mAttributes=v.mAttributes;
    return *this;
}

namespace {
using namespace gpg;

template<class T> void Read(ReadArchive* a,T& v) {
    RRef owner{};
    a->Read(RTYPE_Of<T>(),&v,&owner);
}
template<class T> void Write(WriteArchive* a,T& v) {
    RRef owner{};
    a->Write(RTYPE_Of<T>(),&v,&owner);
}

void Load(ReadArchive* a,void* p,int,RRef*) {                                  // 0x618030
    auto& v=*static_cast<SSTIUnitVariableData*>(p);
    Read(a,v.mUnknown00);
    a->ReadInt(&v.mUnknown04[0]);
    for (unsigned j:{0,1,2}) a->ReadBool(&v.mFlags68[j]);
    for (unsigned j:{0,1,2}) a->ReadFloat(&v.mUnknown2C[j]);
    for (unsigned j:{2,1,3,4}) a->ReadInt(&v.mUnknown04[j]);
    for (unsigned j:{3,5,6,7,8}) a->ReadBool(&v.mFlags68[j]);
    Read(a,v.mJob);
    a->ReadFloat(&v.mUnknown2C[3]);
    for (unsigned j=0;j<3;++j)
        for (auto& group:v.mUnknown3C) a->ReadInt(&group[j]);
    Read(a,v.mUnknown74);
    for (auto& s:v.mUnknown78) a->ReadString(&s);
    for (auto& value:v.mEconomy) Read(a,value);
    for (auto& id:v.mUnknownD4) Read(a,id);
    for (auto& pose:v.mPoses) {
        RRef owner{};
        SER_ReadShared(*a,pose,&owner);                                         // 0x61ad90
    }
    Read(a,static_cast<managed_fastvector<UnitWeaponInfo>&>(v.mWeapons));
    Read(a,v.mAttributes);
    a->ReadInt(&v.mUnknown1C);
    a->ReadInt64(&v.mUnknown20);
    a->ReadBool(&v.mFlags68[10]);
    Read(a,v.mMovement);
    Read(a,v.mPathMove);
    a->ReadUInt(&v.mUnknown18);
    Read(a,static_cast<managed_fastvector<UnitAbilityInfo>&>(v.mAbilities));
    Read(a,static_cast<managed_fastvector<UnitUpgrade>&>(v.mUpgrades));
}

void Save(WriteArchive* a,void* p,int,RRef*) {                                 // 0x618840
    auto& v=*static_cast<SSTIUnitVariableData*>(p);
    Write(a,v.mUnknown00);
    a->WriteInt(v.mUnknown04[0]);
    for (unsigned j:{0,1,2}) a->WriteBool(v.mFlags68[j]);
    for (unsigned j:{0,1,2}) a->WriteFloat(LoadX87(v.mUnknown2C[j]));
    for (unsigned j:{2,1,3,4}) a->WriteInt(v.mUnknown04[j]);
    for (unsigned j:{3,5,6,7,8}) a->WriteBool(v.mFlags68[j]);
    Write(a,v.mJob);
    a->WriteFloat(LoadX87(v.mUnknown2C[3]));
    for (unsigned j=0;j<3;++j)
        for (auto& group:v.mUnknown3C) a->WriteInt(group[j]);
    Write(a,v.mUnknown74);
    for (auto& s:v.mUnknown78) a->WriteString(s);
    for (auto& value:v.mEconomy) Write(a,value);
    for (auto& id:v.mUnknownD4) Write(a,id);
    for (auto& pose:v.mPoses) {
        RRef owner{};
        SER_WriteShared(*a,pose,&owner);
    }
    Write(a,static_cast<managed_fastvector<UnitWeaponInfo>&>(v.mWeapons));
    Write(a,v.mAttributes);
    a->WriteInt(v.mUnknown1C);
    a->WriteInt64(v.mUnknown20);
    a->WriteBool(v.mFlags68[10]);
    Write(a,v.mMovement);
    Write(a,v.mPathMove);
    a->WriteUInt(v.mUnknown18);
    Write(a,static_cast<managed_fastvector<UnitAbilityInfo>&>(v.mAbilities));
    Write(a,static_cast<managed_fastvector<UnitUpgrade>&>(v.mUpgrades));
}
} // namespace

void STI_RegisterUnitVariable() {
    STI_RegisterStates();
    STI_RegisterUnitConstants();
    STI_RegisterUnitCollections();
    ECON_RegisterReflection();
    ANIPOSE_RegisterReflection();
    RTYPE_RegisterSharedPointer<CAniPose>(".?AV?$shared_ptr@VCAniPose@Moho@@@boost@@");
    static BlueprintType<SSTIUnitVariableData> type(
        "SSTIUnitVariableData",".?AUSSTIUnitVariableData@Moho@@",nullptr);
    static SerSaveLoadHelper<SSTIUnitVariableData> serializer(Load,Save);
}
} // namespace Moho
