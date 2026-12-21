#pragma once
#include "sti_entity_support.h"
#include "blueprint_types.h"
#include "sticollections_fixture.h"
#include "../src/moho/STICollections.h"

namespace sti64 {
using namespace stivectors;
using AttachArray=gpg::fastvector<SSTIEntityAttachInfo>;
using UVArray=gpg::fastvector<SSTIUVManipulatorInfo>;
struct Collections {
    STIAttachments& attach;
    STIOrnaments& ornaments;
    STIUVManipulators& uv;
    STIAnimations& animations;
    void* Address(U j) {
        void* objects[]{static_cast<AttachArray*>(&attach),&ornaments,static_cast<UVArray*>(&uv),&animations};
        return objects[j];
    }
    void Reset() {
        attach.ResetStorage();
        uv.ResetStorage();
        Check(attach.mStart==attach.mInline && attach.empty() && attach.capacity()==1);
        Check(uv.mStart==uv.mInline && uv.empty() && uv.capacity()==1);
    }
};
struct Storage {
    STIAttachments attach;
    STIOrnaments ornaments;
    STIUVManipulators uv;
    STIAnimations animations;
    Collections views{attach,ornaments,uv,animations};
};

struct CollectionSetup : EntitySetup {
    gpg::RType* vectors[4]{};
    std::weak_ptr<RScaResource> seen;
    CollectionSetup() {
        STI_RegisterCollections();
        STI_RegisterCollections();
        gpg::SER_RunHelpers();
        Vector<AttachArray>(0);
        Vector<STIOrnaments>(1);
        Vector<UVArray>(2);
        Vector<STIAnimations>(3);
    }
    template<class T> void Vector(U j) {
        auto t=vectors[j]=gpg::RTYPE_Of<T>();
        Check(t && t->IsIndexed() && t->mSize==sizeof(T) && t->mSerLoad && t->mSerSave);
        Check(t->GetName()==t->GetName());
        std::printf("%s %u\n",t->GetName(),unsigned(t->mVersion));
    }
    void Resize(Collections v,U n,U) {
        for (U j=0;j<4;++j) {
            auto idx=vectors[j]->IsIndexed();
            idx->SetCount(v.Address(j),n);
            Check(U(idx->GetCount(v.Address(j)))==n);
        }
    }
    template<class T> void Item(Collections v,U j,U k,T& item) {
        auto ref=vectors[j]->IsIndexed()->SubscriptIndex(v.Address(j),int(k));
        Check(ref.mObj==&item && ref.mType==types[j+1]);
    }
    void Assign(Collections v,U k,const Values& x,const std::shared_ptr<RScaResource>& resource) {
        v.attach[k].mEntity.value=x.attach;
        auto& o=v.ornaments[k];
        o={x.mesh ? &mesh:nullptr,{},x.index0,x.index1,x.f0,x.f1,x.b0,x.b1};
        std::memcpy(&o.mTransform,x.pose,sizeof x.pose);
        auto& u=v.uv[k];
        std::memcpy(u.mValues,x.uv,sizeof x.uv);
        u.mUnknown18=x.index;
        v.animations[k]={x.animation ? resource:nullptr,x.track0,x.track1,x.phase,x.enabled};
    }
    void Expect(Collections v,U k,const Values& x) {
        auto& o=v.ornaments[k];
        auto& u=v.uv[k];
        auto& a=v.animations[k];
        Item(v,0,k,v.attach[k]);
        Item(v,1,k,o);
        Item(v,2,k,u);
        Item(v,3,k,a);
        Check(!o.mMesh || o.mMesh==&mesh);
        if (a.mAnimation) {
            if (seen.expired()) seen=a.mAnimation;
            Check(seen.lock()==a.mAnimation && !seen.owner_before(a.mAnimation) && !a.mAnimation.owner_before(seen));
        }
        stivectors::Verify(x,v.attach[k].mEntity.value,bool(o.mMesh),&o.mTransform,o.mId,o.mBone,
                           o.mScale,o.mUnknown2C,o.mUnknown30,o.mUnknown31,u.mValues,u.mUnknown18,
                           bool(a.mAnimation),a.mId,a.mStartTick,a.mRate,a.mLooping);
    }
    void Verify(Collections v,U i) {
        for (U j=0;j<4;++j) {
            auto idx=vectors[j]->IsIndexed();
            Check(U(idx->GetCount(v.Address(j)))==Count(i));
            bptest::Lexical(vectors[j],v.Address(j));
        }
        std::printf("%u %u\n",U(v.attach.capacity()),U(v.uv.capacity()));
        for (U k=0;k<Count(i);++k) Expect(v,k,Sample(i,k));
    }
};
} // namespace sti64
