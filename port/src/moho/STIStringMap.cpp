#include "STIStringMap.h"
#include "gpg/RSharedPointerType.h"
#include "gpg/Str.h"
#include <new>
#include <utility>

namespace Moho {
namespace {
using namespace gpg;

struct StringMapType final : RType {
    StringMapType() {                                                         // 0x60e1c0
        RTYPE_Register(&typeid(STIStringMap),this,
            ".?AV?$map@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V12@"
            "U?$less@V?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@@2@"
            "V?$allocator@U?$pair@$$CBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@V12@@std@@@2@@std@@");
    }
    const char* GetName() const override {                                     // 0x60a7b0
        static const auto name=STR_Printf("map<%s,%s>",RTYPE_Of<std::string>()->GetName(),
                                          RTYPE_Of<std::string>()->GetName());
        return name.c_str();
    }
    void Init() override {                                                     // 0x60a870
        mSize=sizeof(STIStringMap);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const RRef& ref) const override {                    // 0x60a890
        auto& map=*static_cast<STIStringMap*>(ref.mObj);
        return STR_Printf("%s, size=%d",RType::GetLexical(ref).c_str(),int(map.size()));
    }
    static void Load(ReadArchive* a,void* p,int,RRef*) {                      // 0x60b460
        auto& map=*static_cast<STIStringMap*>(p);
        unsigned count=0;
        a->ReadUInt(&count);
        map.clear();
        for (unsigned i=0;i<count;++i) {
            std::string key,value;
            a->ReadString(&key);
            a->ReadString(&value);
            // 0x60be10 uses unique insertion. The first value wins for a repeated key.
            map.emplace(std::move(key),std::move(value));
        }
    }
    static void Save(WriteArchive* a,void* p,int,RRef*) {                     // 0x60b5f0
        const auto& map=*static_cast<const STIStringMap*>(p);
        a->WriteUInt(unsigned(map.size()));
        for (const auto& entry:map) {
            a->WriteString(entry.first);
            a->WriteString(entry.second);
        }
    }
    static RRef* New(RRef* out) {                                             // 0x60bc60
        *out=REF_MakeDynamic(new STIStringMap);
        return out;
    }
    static void Delete(void* p) { delete static_cast<STIStringMap*>(p); }      // 0x60bd00
    static RRef* Construct(RRef* out,void* p) {                               // 0x60bd40
        *out=REF_MakeDynamic(p ? new(p) STIStringMap : nullptr);
        return out;
    }
    static void Destroy(void* p) { static_cast<STIStringMap*>(p)->~STIStringMap(); } // 0x60bdc0
};
} // namespace

void STI_RegisterStringMap() {
    static StringMapType type;
}

void STI_EnableStringMapLifetime() {
    STI_RegisterStringMap();
    auto* t=gpg::RTYPE_Of<STIStringMap>();
    t->mFuncs[0]=reinterpret_cast<void*>(&StringMapType::New);
    t->mFuncs[3]=reinterpret_cast<void*>(&StringMapType::Construct);
    t->mFuncs[2]=reinterpret_cast<void*>(&StringMapType::Delete);
    t->mFuncs[5]=reinterpret_cast<void*>(&StringMapType::Destroy);
}

gpg::ReadArchive& ReadSTIStrings(gpg::ReadArchive& in,STISharedStrings& out,gpg::RRef* owner) {
    gpg::SER_ReadShared(in,out,owner);
    return in;
}
gpg::WriteArchive& WriteSTIStrings(gpg::WriteArchive& out,const STISharedStrings& value,gpg::RRef* owner) {
    gpg::SER_WriteShared(out,value,owner);
    return out;
}
} // namespace Moho
