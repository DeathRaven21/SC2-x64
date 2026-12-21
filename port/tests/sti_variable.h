#pragma once
#include "sti_collections.h"
#include "stivariable_fixture.h"
#include "scm_fixture.h"
#include "../src/moho/ScmFactory.h"
#include "../src/moho/STIEntityVariable.h"
#include "../src/moho/BatchCache.h"
#include "../src/moho/BatchFactory.h"
#include "gpg/RSharedPointerType.h"

namespace sti64 {
using Variable=Moho::SSTIEntityVariableData;
inline Collections View(Variable& v) {
    return {v.mAttachments,v.mOrnaments,v.mUVManipulators,v.mUserAnimations};
}
inline stivar::Fields Extract(const Variable& v) {
    stivar::Fields x;
    std::memcpy(x.vec,&v.mUnknown0C,sizeof x.vec);
    x.i18=v.mUnknown18;
    std::memcpy(x.f1c,v.mUnknown1C,sizeof x.f1c);
    std::memcpy(x.pose[0],&v.mTransform28,sizeof x.pose[0]);
    std::memcpy(x.pose[1],&v.mTransform44,sizeof x.pose[1]);
    x.f60=v.mUnknown60;
    x.f64=v.mUnknown64;
    x.id=v.mUnknown68.value;
    x.visibility=v.mVisibility;
    x.layer=v.mLayer;
    std::memcpy(x.words,v.mAttributes.mWords,sizeof x.words);
    x.i110=v.mUnknown110;
    x.flags[0]=v.mUnknown114;
    x.flags[1]=v.mUnknown115;
    x.flags[2]=v.mUnknown116;
    x.flags[3]=v.mUnknown117;
    x.flags[4]=v.mUnknown118;
    x.flags[5]=v.mUnknown119;
    x.flags[6]=v.mUnknown11A;
    x.model=bool(v.mScmResource);
    x.mesh=bool(v.mMesh);
    x.strings=bool(v.mStrings);
    return x;
}
struct VariableSetup : CollectionSetup {
    std::unique_ptr<CScmResourceFactory> models;
    gpg::RType* type;
    struct Host final : ResourceFactoryHost {
        void Register(ResourceFactoryBase&) override {}
        void Unregister(ResourceFactoryBase&) override {}
        std::shared_ptr<void> Get(const char*,ResourceWatcher*,gpg::RType* t) override {
            Check(t==gpg::RTYPE_Of<SBatchTextureData>());
            unsigned char bytes[256]{};
            auto data=std::make_shared<SBatchTextureData>();
            Check(data->Assign(16,16,bytes,64));
            return data;
        }
    } host;
    BatchTextureCache icons{&host};
    BatchTextureCache::FilePtr icon;
    VariableSetup() {
        manager.Shutdown();
        models=std::make_unique<CScmResourceFactory>(&manager,anires::Copy);
        STI_RegisterEntityVariable();
        STI_RegisterEntityVariable();
        BATCHTEXTURE_RegisterReflection();
        gpg::SER_RunHelpers();
        manager.Initialize();
        scmtest::Generate(1);
        type=gpg::RTYPE_Of<Variable>();
        Check(type && type->mSize==sizeof(Variable) && type->mSerSave && type->mSerLoad);
        std::printf("%s %u\n",type->GetName(),unsigned(type->mVersion));
        auto* strings=gpg::RTYPE_Of<STIStringMap>();
        Check(strings && strings->mFuncs[0] && strings->mFuncs[2]);
        icon=icons.File("/test.dds",1);
        Check(bool(icon));
        Variable v;
        stivar::VerifyFields(Extract(v),{});
        Check(!v.mStrategicIcon);
    }
    void Fill(Variable& v,const stivar::Fields& x,const std::shared_ptr<RScmResource>& model,
              const STISharedStrings& strings) {
        v.mScmResource=x.model ? model:nullptr;
        v.mMesh=x.mesh ? &mesh:nullptr;
        std::memcpy(&v.mUnknown0C,x.vec,sizeof x.vec);
        v.mUnknown18=x.i18;
        std::memcpy(v.mUnknown1C,x.f1c,sizeof x.f1c);
        std::memcpy(&v.mTransform28,x.pose[0],sizeof x.pose[0]);
        std::memcpy(&v.mTransform44,x.pose[1],sizeof x.pose[1]);
        v.mUnknown60=x.f60;
        v.mUnknown64=x.f64;
        v.mUnknown68.value=x.id;
        v.mVisibility=EVisibilityMode(x.visibility);
        v.mLayer=ELayer(x.layer);
        v.mStrategicIcon=icon;
        std::memcpy(v.mAttributes.mWords,x.words,sizeof x.words);
        v.mStrings=x.strings ? strings:nullptr;
        v.mUnknown110=x.i110;
        v.mUnknown114=x.flags[0];
        v.mUnknown115=x.flags[1];
        v.mUnknown116=x.flags[2];
        v.mUnknown117=x.flags[3];
        v.mUnknown118=x.flags[4];
        v.mUnknown119=x.flags[5];
        v.mUnknown11A=x.flags[6];
    }
    void ExpectVariable(Variable& v,U i) {
        stivar::VerifyFields(Extract(v),stivar::Sample(i));
        Check(v.mStrategicIcon==icon && (!v.mMesh || v.mMesh==&mesh));
        if (v.mStrings) Check(*v.mStrings==stistr::Expected(13));
        auto arrays=View(v);
        Verify(arrays,i);
    }
};
} // namespace sti64
