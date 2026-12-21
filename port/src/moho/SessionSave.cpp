#include "SessionSave.h"
#include "BlueprintType.h"
#include "STIStates.h"
#include "gpg/RSharedPointerType.h"
#include "gpg/Str.h"

namespace Moho {
namespace {
using namespace gpg;

class SelectionSetType final : public RType {
public:
    SelectionSetType() {                                                       // 0xa934d0
        RTYPE_Register(&typeid(SavedSelectionSets),this,
            ".?AV?$multimap@VEntId@Moho@@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@"
            "U?$less@VEntId@Moho@@@4@V?$allocator@U?$pair@$$CBVEntId@Moho@@V?$basic_string@D"
            "U?$char_traits@D@std@@V?$allocator@D@2@@std@@@std@@@4@@std@@");
    }
    const char* GetName() const override {                                     // 0xa90360
        static const auto name=STR_Printf("multimap<%s,%s>",RTYPE_Of<EntId>()->GetName(),
                                          RTYPE_Of<std::string>()->GetName());
        return name.c_str();
    }
    void Init() override {                                                     // 0xa90420
        mSize=sizeof(SavedSelectionSets);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {                    // 0xa90440
        auto& map=*static_cast<SavedSelectionSets*>(ref.mObj);
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),int(map.size()));
    }
    static void Load(ReadArchive* a,void* p,int,RRef* owner) {                 // 0xa91220
        auto& sets=*static_cast<SavedSelectionSets*>(p);
        unsigned count=0;
        a->ReadUInt(&count);
        sets.clear();
        for (unsigned i=0;i<count;++i) {
            EntId unit{0xf0000000u};
            std::string name;
            a->Read(RTYPE_Of<EntId>(),&unit,owner);
            a->ReadString(&name);
            // 0xa906d0 takes the right branch on equal IDs, retaining the
            // input order across multiple named groups of the same unit.
            sets.emplace(unit.value,std::move(name));
        }
    }
    static void Save(WriteArchive* a,void* p,int,RRef* owner) {                // 0xa913e0
        auto& sets=*static_cast<SavedSelectionSets*>(p);
        a->WriteUInt(unsigned(sets.size()));
        for (auto& entry:sets) {
            EntId unit{entry.first};
            a->Write(RTYPE_Of<EntId>(),&unit,owner);
            a->WriteString(entry.second);
        }
    }
};

void Load(ReadArchive* a,void* p,int version,RRef*) {                          // 0xa93ce0
    auto& session=*static_cast<SSessionSaveData*>(p);
    RRef owner{};
    a->Read(RTYPE_Of<SavedSelectionSets>(),&session.mSelectionSets,&owner);
    session.mVersion2=version>=2;
}
void Save(WriteArchive* a,void* p,int version,RRef*) {                         // 0xa93d30
    auto& session=*static_cast<SSessionSaveData*>(p);
    RRef owner{};
    a->Write(RTYPE_Of<SavedSelectionSets>(),&session.mSelectionSets,&owner);
    session.mVersion2=version>=2;
}
} // namespace

void SESSION_RegisterSaveData() {
    STI_RegisterStates();
    static SelectionSetType sets;
    static BlueprintType<SSessionSaveData> type(                              // 0xa8dc00
        "SSessionSaveData",".?AUSSessionSaveData@Moho@@",[](auto& t) {
            t.Defaults();
            t.mVersion=2;
        });
    static SerSaveLoadHelper<SSessionSaveData> fields(Load,Save);             // 0xa90520
}

ReadArchive& ReadSessionSaveData(ReadArchive& a,std::shared_ptr<SSessionSaveData>& data,RRef* owner) {
    SER_ReadShared(a,data,owner);
    return a;
}
WriteArchive& WriteSessionSaveData(WriteArchive& a,const std::shared_ptr<SSessionSaveData>& data,
                                   RRef* owner) {
    SER_WriteShared(a,data,owner);
    return a;
}
} // namespace Moho
