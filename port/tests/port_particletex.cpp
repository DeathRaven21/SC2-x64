#include "particletex_fixture.h"
#include "../src/moho/ParticleTexture.h"
#include "../src/moho/D3DDevice.h"
#include "gpg/Archive.h"

namespace ptx {
using namespace Moho;
using Texture=CParticleTexture;
using Ptr=ParticleTexturePtr;

static gpg::RType *texture,*pointer;
struct Sheet : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
static auto sheet=std::make_shared<Sheet>();
struct Host final : D3DDeviceServices {
    std::shared_ptr<ID3DTextureSheet> LoadDeferredTexture(const char* path,Moho::ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher);
        return LoadSheet(path,0,fallback) ? sheet : nullptr;
    }
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char*,Moho::ResourceWatcher*,bool) override { std::abort(); }
    std::shared_ptr<ID3DTextureSheet> CreateTexture(U,U,U,bool) override { std::abort(); }
    void RestoreResources(bool) override {}
    void LoseResources() override {}
    void ShutdownResources() override {}
    void ResetCache() override {}
    std::unique_ptr<D3DShaderLibrary> CreateShaders(const char*) override { return {}; }
};

void Info(gpg::RType* t,int size) {
    std::printf("%s %d %d %d %d %d %d %d %d\n",t->GetName(),t->mSize==size,t->mVersion,
        t->mSerSaveConstructArgs!=nullptr,t->mSerLoadConstruct!=nullptr,t->mSerSave!=nullptr,
        t->mSerLoad!=nullptr,t->mFuncs[2]!=nullptr,gpg::RTYPE_FindNamed(t->GetName())==t);
}

void Setup() {
    PARTICLETEXTURE_RegisterReflection();
    PARTICLETEXTURE_RegisterReflection();
    texture=gpg::RTYPE_Of<Texture>();
    pointer=gpg::RTYPE_Of<Ptr>();
    for (int i=0;i<2;++i) {
        if (i) gpg::SER_RunHelpers();
        Info(texture,sizeof(Texture));
        Info(pointer,sizeof(Ptr));
    }
    CD3DDevice::Get().SetResources(std::make_unique<Host>());
    Check(!Texture::Resolve(nullptr));
}

void Test(FILE* f,const char* name,unsigned mode) {
    Ptr source(new Texture(name)),other(new Texture(name)),empty;
    Check(source->GetName()==name);
    auto* iface=pointer->IsPointer();
    Check(iface && iface==pointer->IsIndexed());
    for (auto* p:{&source,&empty}) {
        auto ref=gpg::REF_MakeDynamic(p);
        auto item=iface->SubscriptIndex(p,8);
        Check(ref.mType==pointer && ref.mObj==p && item.mType==texture && item.mObj==p->get());
        std::printf("%d ",iface->GetCount(p));
        ShowLexical(pointer->GetLexical(ref));
    }
    for (int i=0;i<3;++i) {
        auto t=Texture::Resolve(source.get());
        std::printf("R%d %d ",bool(t),int(sheet.use_count()));
    }

    auto file=std::shared_ptr<FILE>(f,[](FILE*){});
    {
        gpg::BinaryWriteArchive a(file);
        if (mode<2) {
            for (auto* p:{&source,&empty,&source,&other}) a.Write(pointer,p,nullptr);
        } else if (mode==2) {
            gpg::SerSaveConstructResult result;
            texture->mSerSaveConstructArgs(&a,source.get(),0,nullptr,&result);
            std::printf("S%d %d ",result.mState,result.mSaveFields);
        } else {
            a.WritePointer(gpg::REF_MakeDynamic(source.get()),gpg::kTrackShared,nullptr);
        }
    }
    TraceFile(f);
    gpg::BinaryReadArchive a(file);
    if (mode<2) {
        Ptr one,two,three,four;
        if (mode) two=source;
        for (auto* p:{&one,&two,&three,&four}) a.Read(pointer,p,nullptr);
        std::printf("T%d %d %d %d %d %d %d %s",one.get()==three.get(),!two,one.get()!=four.get(),
                    one->mRefCount.load(),four->mRefCount.load(),source->mRefCount.load(),
                    a.mPointers[0].mState,one->GetName().c_str());
    } else if (mode==2) {
        gpg::SerConstructResult result;
        texture->mSerLoadConstruct(&a,0,nullptr,&result);
        auto* t=static_cast<Texture*>(result.mObj);
        std::printf("C%d %d %d %s",result.mState,result.mLoadFields,result.mType==texture,t->GetName().c_str());
        gpg::RRef{t,texture}.Delete();
    } else {
        auto* info=a.ReadPointer(nullptr);
        if (info->mState==gpg::kTrackUnowned) info->mState=gpg::kTrackShared;
        auto ref=gpg::REF_UpcastStatic({info->mObj,info->mType},texture);
        Ptr p(static_cast<Texture*>(ref.mObj));
        std::printf("P%d %s",info->mState,p->GetName().c_str());
    }
}

void Finish() {
    Check(sheet.use_count()==1);
    CD3DDevice::Get().SetResources({});
}
} // namespace ptx
int main(int argc,char** argv) { return ptx::Run(argc,argv,"particletex64.tmp"); }
