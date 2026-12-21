#include "ReconArchive.h"
#include "AiReconDB.h"
#include "ArchiveFields.h"
#include "BlueprintType.h"
#include "ReconBlip.h"
#include "gpg/RVectorType.h"

namespace gpg {
// These are references to EntityDB-owned blips. There is no per-item
// pointer type record on the wire (0x682ba0, 0x682cf0).
template<> void RVectorType<Moho::ReconBlip*>::Load(ReadArchive* a,void* p,int,RRef*) {
    unsigned count=0;
    a->ReadUInt(&count);
    Vector data;
    data.reserve(count);
    for (unsigned i=0;i<count;++i) {
        Moho::ReconBlip* value=nullptr;
        Moho::archive_fields::TransferUnowned(*a,value);
        data.push_back(value);
    }
    data.swap(*static_cast<Vector*>(p));
}
template<> void RVectorType<Moho::ReconBlip*>::Save(WriteArchive* a,void* p,int,RRef* owner) {
    auto& data=*static_cast<Vector*>(p);
    a->WriteUInt(unsigned(data.size()));
    for (auto* blip:data) a->WritePointer(REF_MakeDynamic(blip),kTrackUnowned,owner);
}
} // namespace gpg

namespace Moho {
namespace {
using namespace gpg;

template<class Archive> void Key(Archive* a,void* p,int,RRef*) {              // 0x6862d0, 0x686350
    auto& key=*static_cast<SReconKey*>(p);
    archive_fields::Field<WeakPtr<Entity>>(*a,key.mSource);
    archive_fields::Field(*a,key.mId);
}

struct ReconMapType final : RType {
    ReconMapType() {
        RTYPE_Register(&typeid(ReconBlipMap),this,
            ".?AV?$multimap@USReconKey@Moho@@PAVReconBlip@2@U?$less@USReconKey@Moho@@@std@@"
            "V?$allocator@U?$pair@$$CBUSReconKey@Moho@@PAVReconBlip@2@@std@@@5@@std@@");
    }
    const char* GetName() const override {                                    // 0x681fa0
        static const auto name=STR_Printf("multimap<%s,%s>",RTYPE_Of<SReconKey>()->GetName(),
                                          RTYPE_Of<ReconBlip*>()->GetName());
        return name.c_str();
    }
    void Init() override {                                                     // 0x682050
        mSize=sizeof(ReconBlipMap);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {                   // 0x682070
        const auto& data=*static_cast<ReconBlipMap*>(ref.mObj);
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),int(data.size()));
    }
    static void Load(ReadArchive* a,void* p,int,RRef* owner) {                 // 0x683550
        auto& data=*static_cast<ReconBlipMap*>(p);
        unsigned n=0;
        a->ReadUInt(&n);
        data.clear();
        for (unsigned i=0;i<n;++i) {
            SReconKey key;
            a->Read(RTYPE_Of<SReconKey>(),&key,owner);
            auto* info=a->ReadPointer(owner);
            auto* blip=info->mObj ? static_cast<ReconBlip*>(
                REF_UpcastStatic({info->mObj,info->mType},RTYPE_Of<ReconBlip>()).mObj) : nullptr;
            // Preserve all contacts with the same ID, in insertion order.
            data.emplace(key,blip);
        }
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {                // 0x683750
        auto& data=*static_cast<ReconBlipMap*>(p);
        a->WriteUInt(unsigned(data.size()));
        for (auto& entry:data) {
            a->Write(RTYPE_Of<SReconKey>(),const_cast<SReconKey*>(&entry.first),owner);
            a->WritePointer(REF_MakeDynamic(entry.second),kTrackUnowned,owner);
        }
    }
};
} // namespace

void RECON_RegisterKeys() {
    RECON_RegisterArchive();
    static BlueprintType<SReconKey> key("SReconKey",".?AUSReconKey@Moho@@",nullptr);
    static SerSaveLoadHelper<SReconKey> transfer(Key<ReadArchive>,Key<WriteArchive>);
    RTYPE_RegisterVector<ReconBlip*>(
        ".?AV?$vector@PAVReconBlip@Moho@@V?$allocator@PAVReconBlip@Moho@@@std@@@std@@");
    static ReconMapType map;
}
} // namespace Moho
