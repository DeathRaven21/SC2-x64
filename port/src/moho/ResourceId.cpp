#include "ResourceId.h"
#include "gpg/Archive.h"
#include "gpg/Str.h"

namespace Moho {
void RResId::Assign(const char* name) {                                       // 0x4d5da0
    mName=gpg::STR_ToLower(name);
    gpg::STR_Replace(&mName,"\\","/");
}

namespace {
struct RResIdType : gpg::RType {
    std::string GetLexical(const gpg::RRef& ref) const override {             // 0x4d59a0
        return static_cast<RResId*>(ref.mObj)->mName;
    }
    bool SetLexical(const gpg::RRef& ref,const char* text) const override {   // 0x4d5980
        static_cast<RResId*>(ref.mObj)->Assign(text);
        return true;
    }
};

struct RResIdTypeInfo final : RResIdType {
    RResIdTypeInfo() {                                                        // 0x4d59e0
        gpg::RTYPE_Register(&typeid(RResId),this,".?AVRResId@Moho@@");
    }
    const char* GetName() const override { return "RResId"; }                // 0x4d5a50
    void Init() override { mSize=sizeof(RResId); Finish(); }                 // 0x4d5a40
};

void Load(gpg::ReadArchive* in,void* object,int,gpg::RRef*) {                 // 0x4d5bd0
    in->ReadString(&static_cast<RResId*>(object)->mName);
}
void Save(gpg::WriteArchive* out,void* object,int,gpg::RRef*) {               // 0x4d5bf0
    out->WriteString(static_cast<RResId*>(object)->mName);
}
} // namespace

void RegisterResourceId() {
    static RResIdTypeInfo type;                                               // 0x10655e0
    static gpg::SerSaveLoadHelper<RResId> serializer(Load,Save);             // 0x1065600
}
} // namespace Moho
