#include "GSMGameData.h"
#include "BlueprintType.h"
#include "gpg/Archive.h"
#include "gpg/Str.h"
#include <utility>

namespace {
using Names=std::set<std::string>;
struct NamesType final : gpg::RType {
    NamesType() {
        gpg::RTYPE_Register(&typeid(Names),this,
            ".?AV?$set@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"
            "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@"
            "V?$allocator@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@@std@@");
    }
    const char* GetName() const override {                                    // 0xadd230
        static const auto name=gpg::STR_Printf("set<%s>",gpg::RTYPE_Of<std::string>()->GetName());
        return name.c_str();
    }
    void Init() override {
        mSize=sizeof(Names);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const gpg::RRef& ref) const override {
        const auto& names=*static_cast<const Names*>(ref.mObj);
        return gpg::STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),int(names.size()));
    }
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {             // 0xade290
        auto& names=*static_cast<Names*>(p);
        unsigned count=0;
        a->ReadUInt(&count);
        names.clear();
        for (unsigned i=0;i<count;++i) {
            std::string name;
            a->ReadString(&name);
            names.insert(std::move(name));
        }
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {            // 0xade370
        const auto& names=*static_cast<const Names*>(p);
        a->WriteUInt(unsigned(names.size()));
        for (const auto& s:names) a->WriteString(s);
    }
};

void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef*) {                  // 0xae2ac0
    auto& v=*static_cast<GSMGameData*>(p);
    a->ReadInt64(&v.mId);
    a->ReadInt64(&v.mUnknown08);
    a->ReadUInt(&v.mUnknown14);
    // The original inserts new entries into the existing multimap. Equal keys
    // keep both their records and their insertion order (0xadd560).
    unsigned count=0;
    a->ReadUInt(&count);
    for (unsigned i=0;i<count;++i) {
        unsigned char key=0;
        GSMPlayerData player;
        gpg::RRef owner{};
        a->ReadUChar(&key);
        a->Read(gpg::RTYPE_Of<GSMPlayerData>(),&player,&owner);
        v.mPlayers.emplace(key,std::move(player));
    }
    a->ReadUChar(&v.mUnknown24);
    a->ReadUChar(&v.mUnknown25);
    a->ReadUInt(&v.mUnknown28);
    a->ReadUInt64(&v.mUnknown38);
    a->ReadUInt(&v.mUnknown40);
    a->ReadUShort(&v.mUnknown44);
    a->ReadString(&v.mUnknown48);
    a->ReadString(&v.mUnknown64);
    a->ReadUChar(&v.mUnknown80);
    a->ReadString(&v.mUnknown84);
    a->ReadString(&v.mVictory);
    a->ReadUInt(&v.mUnknownBC);
    a->ReadUInt(&v.mUnknownC0);
    gpg::RRef options{};
    a->Read(gpg::RTYPE_Of<Names>(),&v.mOptions,&options);
    a->ReadBool(&v.mUnknownD0);
    a->ReadInt(&v.mUnknownD4);
    a->ReadInt(&v.mUnknownD8);
    a->ReadBool(&v.mUnknownDC);
    a->ReadBool(&v.mUnknownDD);
    a->ReadString(&v.mSpawn);
    a->ReadInt(&v.mUnitCap);
    a->ReadString(&v.mUnknown100);
    a->ReadString(&v.mUnknown11C);
    a->ReadString(&v.mUnknown138);
    a->ReadBool(&v.mUnknown154);
    a->ReadInt(&v.mUnknown158);
    a->ReadBool(&v.mUnknown15C);
    a->ReadString(&v.mUnknown160);
    a->ReadBool(&v.mUnknown17C);
    a->ReadString(&v.mUnknown180);
    a->ReadBool(&v.mUnknown19C);
    a->ReadBool(&v.mUnknown1A4);
    a->ReadBool(&v.mUnknown1A5);
    a->ReadFloat(&v.mUnknown1A8);
    a->ReadFloat(&v.mUnknown1AC);
    a->ReadBool(&v.mUnknown1B4);
    a->ReadBool(&v.mUnknown1B5);
    a->ReadBool(&v.mUnknown1B6);
}

void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef*) {                  // 0xae2f20
    auto& v=*static_cast<GSMGameData*>(p);
    a->WriteInt64(v.mId);
    a->WriteInt64(v.mUnknown08);
    a->WriteUInt(v.mUnknown14);
    a->WriteUInt(unsigned(v.mPlayers.size()));
    for (auto& entry:v.mPlayers) {
        gpg::RRef owner{};
        a->WriteUChar(entry.first);
        a->Write(gpg::RTYPE_Of<GSMPlayerData>(),&entry.second,&owner);
    }
    a->WriteUChar(v.mUnknown24);
    a->WriteUChar(v.mUnknown25);
    a->WriteUInt(v.mUnknown28);
    a->WriteUInt64(v.mUnknown38);
    a->WriteUInt(v.mUnknown40);
    a->WriteUShort(v.mUnknown44);
    a->WriteString(v.mUnknown48);
    a->WriteString(v.mUnknown64);
    a->WriteUChar(v.mUnknown80);
    a->WriteString(v.mUnknown84);
    a->WriteString(v.mVictory);
    a->WriteUInt(v.mUnknownBC);
    a->WriteUInt(v.mUnknownC0);
    gpg::RRef options{};
    a->Write(gpg::RTYPE_Of<Names>(),&v.mOptions,&options);
    a->WriteBool(v.mUnknownD0);
    a->WriteInt(v.mUnknownD4);
    a->WriteInt(v.mUnknownD8);
    a->WriteBool(v.mUnknownDC);
    a->WriteBool(v.mUnknownDD);
    a->WriteString(v.mSpawn);
    a->WriteInt(v.mUnitCap);
    a->WriteString(v.mUnknown100);
    a->WriteString(v.mUnknown11C);
    a->WriteString(v.mUnknown138);
    a->WriteBool(v.mUnknown154);
    a->WriteInt(v.mUnknown158);
    a->WriteBool(v.mUnknown15C);
    a->WriteString(v.mUnknown160);
    a->WriteBool(v.mUnknown17C);
    a->WriteString(v.mUnknown180);
    a->WriteBool(v.mUnknown19C);
    a->WriteBool(v.mUnknown1A4);
    a->WriteBool(v.mUnknown1A5);
    a->WriteFloat(v.mUnknown1A8);
    a->WriteFloat(v.mUnknown1AC);
    a->WriteBool(v.mUnknown1B4);
    a->WriteBool(v.mUnknown1B5);
    a->WriteBool(v.mUnknown1B6);
}
} // namespace

void GSMGameData::RegisterReflection() {
    GSMPlayerData::RegisterReflection();
    static NamesType sets;
    static Moho::BlueprintType<GSMGameData> type("GSMGameData",".?AUGSMGameData@@",
        [](auto& t) { t.Defaults(); });                                       // 0xadc380
    static gpg::SerSaveLoadHelper<GSMGameData> fields(Load,Save);
}
