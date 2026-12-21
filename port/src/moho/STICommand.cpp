#include "STICommand.h"
#include "BlueprintType.h"
#include "LuaTransfer.h"
#include "STIEntityInfo.h"
#include "gpg/Archive.h"
#include "../gpg/FloatMath.h"

namespace Moho {
namespace {
using namespace gpg;

SSTITarget CopyTarget(const SSTITarget& t) {
    const auto& p=t.mPosition;
    return {t.mType,t.mEntity,{LoadX87(p.x),LoadX87(p.y),LoadX87(p.z)}};
}

template<class T> void ReadField(ReadArchive* a,T& field) {
    RRef owner{};
    a->Read(RTYPE_Of<T>(),&field,&owner);
}
template<class T> void WriteField(WriteArchive* a,T& field) {
    RRef owner{};
    a->Write(RTYPE_Of<T>(),&field,&owner);
}

void LoadConstant(ReadArchive* a,void* p,int,RRef*) {                         // 0x603010, 0x6043a0, 0x604720
    auto& c=*static_cast<SSTICommandConstantData*>(p);
    a->ReadInt(&c.mFormationId);
    ReadField(a,c.mOrientation);
    a->ReadFloat(&c.mScale);
    RRef owner{};
    ReadEntityPointer(*a,c.mBlueprint,&owner);                                // 0x604b20
    a->ReadString(&c.mData);
}
void SaveConstant(WriteArchive* a,void* p,int,RRef*) {                        // 0x603020, 0x6047b0
    auto& c=*static_cast<SSTICommandConstantData*>(p);
    a->WriteInt(c.mFormationId);
    WriteField(a,c.mOrientation);
    a->WriteFloat(LoadX87(c.mScale));
    RRef owner{};
    WriteEntityPointer(*a,c.mBlueprint,&owner);                               // 0x604b30
    a->WriteString(c.mData);
}

void LoadVariable(ReadArchive* a,void* p,int,RRef*) {                         // 0x603330, 0x604860
    auto& v=*static_cast<SSTICommandVariableData*>(p);
    ReadField<fastvector<EntId>>(a,v.mEntities);
    ReadField(a,v.mType);
    ReadField(a,v.mTarget);
    ReadField(a,v.mSecondaryTarget);
    ReadField<fastvector<SOCellPos>>(a,v.mCells);
    a->ReadInt(&v.mUnknown60);
    a->ReadInt(&v.mUnknown64);
    a->ReadFloat(&v.mUnknown68);
    a->ReadFloat(&v.mUnknown6C);
    a->ReadUInt(&v.mUnknown70);
}
void SaveVariable(WriteArchive* a,void* p,int,RRef*) {                        // 0x603340, 0x6049b0
    auto& v=*static_cast<SSTICommandVariableData*>(p);
    WriteField<fastvector<EntId>>(a,v.mEntities);
    WriteField(a,v.mType);
    WriteField(a,v.mTarget);
    WriteField(a,v.mSecondaryTarget);
    WriteField<fastvector<SOCellPos>>(a,v.mCells);
    a->WriteInt(v.mUnknown60);
    a->WriteInt(v.mUnknown64);
    a->WriteFloat(LoadX87(v.mUnknown68));
    a->WriteFloat(LoadX87(v.mUnknown6C));
    a->WriteUInt(v.mUnknown70);
}
} // namespace

SSTICommandConstantData::SSTICommandConstantData(const SUnitCommand& cmd)
    : mId(cmd.mId),mFormationId(cmd.mFormationId),mOrientation(Quaternionf::Load(cmd.mOrientation)),
      mScale(LoadX87(cmd.mScale)),mBlueprint(cmd.mBlueprint),mData(LuaEncode(cmd.mData)) {}

SSTICommandConstantData::SSTICommandConstantData(const SSTICommandConstantData& c)
    : mId(c.mId),mFormationId(c.mFormationId),mOrientation(Quaternionf::Load(c.mOrientation)),
      mScale(LoadX87(c.mScale)),mBlueprint(c.mBlueprint),mData(c.mData) {}

SSTICommandConstantData& SSTICommandConstantData::operator=(const SSTICommandConstantData& c) {
    mId=c.mId;
    mFormationId=c.mFormationId;
    mOrientation=Quaternionf::Load(c.mOrientation);
    mScale=LoadX87(c.mScale);
    mBlueprint=c.mBlueprint;
    mData=c.mData;
    return *this;
}

SSTICommandVariableData::SSTICommandVariableData(const SUnitCommand& cmd)
    : mType(cmd.mType),mTarget(CopyTarget(cmd.mTarget)),mSecondaryTarget(CopyTarget(cmd.mSecondaryTarget)),
      mCells(cmd.mCells),mUnknown60(cmd.mUnknown70),mUnknown64(cmd.mUnknown74),
      mUnknown68(LoadX87(cmd.mUnknown78)),mUnknown6C(LoadX87(cmd.mUnknown7C)) {}

SSTICommandVariableData::SSTICommandVariableData(const SSTICommandVariableData& v)
    : mEntities(v.mEntities),mType(v.mType),mTarget(CopyTarget(v.mTarget)),
      mSecondaryTarget(CopyTarget(v.mSecondaryTarget)),mCells(v.mCells),
      mUnknown60(v.mUnknown60),mUnknown64(v.mUnknown64),mUnknown68(LoadX87(v.mUnknown68)),
      mUnknown6C(LoadX87(v.mUnknown6C)),mUnknown70(v.mUnknown70) {}

SSTICommandVariableData& SSTICommandVariableData::operator=(const SSTICommandVariableData& v) {
    mEntities=v.mEntities;
    mType=v.mType;
    mTarget=CopyTarget(v.mTarget);
    mSecondaryTarget=CopyTarget(v.mSecondaryTarget);
    mCells=v.mCells;
    mUnknown60=v.mUnknown60;
    mUnknown64=v.mUnknown64;
    mUnknown68=LoadX87(v.mUnknown68);
    mUnknown6C=LoadX87(v.mUnknown6C);
    mUnknown70=v.mUnknown70;
    return *this;
}

void STI_RegisterCommands() {
    UNITCOMMAND_RegisterEnums();
    STI_RegisterCommandVectors();
    STI_RegisterEntityInfo();
    STITARGET_RegisterReflection();
    static BlueprintType<SSTICommandConstantData> constant("SSTICommandConstantData",
        ".?AUSSTICommandConstantData@Moho@@",nullptr);
    static SerSaveLoadHelper<SSTICommandConstantData> fixed(LoadConstant,SaveConstant);
    static BlueprintType<SSTICommandVariableData> variable("SSTICommandVariableData",
        ".?AUSSTICommandVariableData@Moho@@",nullptr);
    static SerSaveLoadHelper<SSTICommandVariableData> changing(LoadVariable,SaveVariable);
}

} // namespace Moho
