#include "ParticleTexture.h"
#include "ParticleServices.h"
#include "gpg/Archive.h"

namespace Moho {

std::shared_ptr<ID3DTextureSheet> CParticleTexture::Resolve(CParticleTexture* texture) {
    if (!texture) return {};
    if (!texture->mSheet) {
        if (auto* resources=ParticleServices::Resources())
            texture->mSheet=resources->LoadDeferredTexture(texture->mName.c_str(),nullptr,true);
    }
    return texture->mSheet;
}

namespace {
struct CParticleTextureTypeInfo final : gpg::RType {
    CParticleTextureTypeInfo() {                                                 // 0x4bb490
        gpg::RTYPE_Register(&typeid(CParticleTexture),this,".?AVCParticleTexture@Moho@@");
    }
    void Init() override {                                                       // 0x4bb4f0
        mSize=sizeof(CParticleTexture);
        Finish();
    }
    const char* GetName() const override { return "CParticleTexture"; }           // 0x4bb500
};

void SaveName(gpg::WriteArchive* a,void* p,int,gpg::RRef*,gpg::SerSaveConstructResult* result) {
    a->WriteString(static_cast<CParticleTexture*>(p)->GetName());                // 0x4bb6e0
    result->mState=gpg::kTrackUnowned;
    result->mSaveFields=false;
}

void ConstructTexture(gpg::ReadArchive* a,int,gpg::RRef*,gpg::SerConstructResult* result) {
    std::string name;
    a->ReadString(&name);                                                        // 0x4bb820
    result->SetUnowned(gpg::REF_MakeDynamic(new CParticleTexture(name.c_str())),1);
}

void DeleteTexture(void* p) { delete static_cast<CParticleTexture*>(p); }       // 0x4bc4e0

struct ParticlePointerType final : gpg::RType,gpg::RIndexed {
    ParticlePointerType() {                                                      // 0x73c400
        gpg::RTYPE_Register(&typeid(ParticleTexturePtr),this,
                            ".?AV?$CountedPtr@VCParticleTexture@Moho@@@Moho@@");
    }
    const char* GetName() const override {                                        // 0x73b200
        static const std::string name=std::string("CountedPtr<")+
            gpg::RTYPE_Of<CParticleTexture>()->GetName()+">";
        return name.c_str();
    }
    void Init() override {                                                       // 0x73b2a0
        mSize=sizeof(ParticleTexturePtr);
        mVersion=1;
        mSerLoad=Load;
        mSerSave=Save;
    }
    std::string GetLexical(const gpg::RRef& ref) const override {                // 0x73b2c0
        auto* target=static_cast<ParticleTexturePtr*>(ref.mObj)->get();
        if (!target) return "NULL";
        return "["+gpg::RTYPE_Of<CParticleTexture>()->GetLexical(gpg::REF_MakeDynamic(target))+"]";
    }
    const gpg::RIndexed* IsIndexed() const override { return this; }             // 0x73b440
    const gpg::RIndexed* IsPointer() const override { return this; }             // 0x73b450
    int GetCount(void* p) const override {                                       // 0x73b460
        return static_cast<ParticleTexturePtr*>(p)->get()!=nullptr;
    }
    gpg::RRef SubscriptIndex(void* p,int) const override {                        // 0x73b470
        return gpg::REF_MakeDynamic(static_cast<ParticleTexturePtr*>(p)->get()); // 0x4bd0c0
    }
    static void Load(gpg::ReadArchive* a,void* p,int,gpg::RRef* owner) {         // 0x73ba20
        auto* info=a->ReadPointer(owner);                                        // 0x73c1b0
        CParticleTexture* target=nullptr;
        if (info->mObj) {
            if (info->mState==gpg::kTrackUnowned) info->mState=gpg::kTrackShared;
            auto r=gpg::REF_UpcastStatic({info->mObj,info->mType},gpg::RTYPE_Of<CParticleTexture>());
            target=static_cast<CParticleTexture*>(r.mObj);
        }
        auto& slot=*static_cast<ParticleTexturePtr*>(p);
        if (slot.get()!=target) slot.reset(target);
    }
    static void Save(gpg::WriteArchive* a,void* p,int,gpg::RRef* owner) {        // 0x73ba80
        auto* target=static_cast<ParticleTexturePtr*>(p)->get();
        a->WritePointer(gpg::REF_MakeDynamic(target),gpg::kTrackShared,owner);
    }
};
} // namespace

void PARTICLETEXTURE_RegisterReflection() {
    static CParticleTextureTypeInfo texture;
    static gpg::SerSaveConstructHelper<CParticleTexture> save(SaveName);
    static gpg::SerConstructHelper<CParticleTexture> load(ConstructTexture,DeleteTexture);
    static ParticlePointerType pointer;
}

} // namespace Moho
