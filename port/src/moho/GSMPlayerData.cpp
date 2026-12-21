#include "GSMPlayerData.h"
#include "BlueprintType.h"
#include "gpg/Archive.h"

namespace {
// The runtime map at +0x94 and the flags at +0x08 and +0x3c participate
// in ordinary player copies (0xa7c5b0) but neither archive helper visits them.
void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {                       // 0xae3310
    auto& v=*static_cast<GSMPlayerData*>(p);
    a->ReadInt64(&v.mId);
    a->ReadFloat(&v.mUnknown0C);
    a->ReadUInt(&v.mUnknown10);
    a->ReadInt(&v.mUnknown14);
    a->ReadInt(&v.mUnknown18);
    a->ReadInt(&v.mUnknown1C);
    a->ReadInt(&v.mUnknown20);
    a->ReadInt(&v.mUnknown24);
    a->ReadUChar(&v.mUnknown28);
    a->ReadUChar(&v.mUnknown29);
    a->ReadBool(&v.mUnknown2A);
    a->ReadBool(&v.mUnknown2B);
    a->ReadBool(&v.mUnknown2C);
    a->ReadBool(&v.mUnknown2D);
    a->ReadBool(&v.mUnknown2E);
    a->ReadUInt(&v.mUnknown30);
    a->ReadBool(&v.mUnknown34);
    a->ReadUChar(&v.mUnknown35);
    a->ReadBool(&v.mUnknown36);
    a->ReadFloat(&v.mUnknown38);
    a->ReadString(&v.mUnknown40);
    a->ReadString(&v.mUnknown5C);
    a->ReadString(&v.mDifficulty);
}
void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {                      // 0xae3460
    auto& v=*static_cast<GSMPlayerData*>(p);
    a->WriteInt64(v.mId);
    a->WriteFloat(v.mUnknown0C);
    a->WriteUInt(v.mUnknown10);
    a->WriteInt(v.mUnknown14);
    a->WriteInt(v.mUnknown18);
    a->WriteInt(v.mUnknown1C);
    a->WriteInt(v.mUnknown20);
    a->WriteInt(v.mUnknown24);
    a->WriteUChar(v.mUnknown28);
    a->WriteUChar(v.mUnknown29);
    a->WriteBool(v.mUnknown2A);
    a->WriteBool(v.mUnknown2B);
    a->WriteBool(v.mUnknown2C);
    a->WriteBool(v.mUnknown2D);
    a->WriteBool(v.mUnknown2E);
    a->WriteUInt(v.mUnknown30);
    a->WriteBool(v.mUnknown34);
    a->WriteUChar(v.mUnknown35);
    a->WriteBool(v.mUnknown36);
    a->WriteFloat(v.mUnknown38);
    a->WriteString(v.mUnknown40);
    a->WriteString(v.mUnknown5C);
    a->WriteString(v.mDifficulty);
}
} // namespace

void GSMPlayerData::RegisterReflection() {
    static Moho::BlueprintType<GSMPlayerData> type("GSMPlayerData",".?AUGSMPlayerData@@",
        [](auto& t) { t.Defaults(); });                                       // 0xadc5b0
    static gpg::SerSaveLoadHelper<GSMPlayerData> fields(Load,Save);
}
