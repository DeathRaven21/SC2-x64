#include "../src/moho/PhysBodyArchive.h"
#include "../src/moho/PhysConstantsReflect.h"
#include "blueprint_types.h"
#include "physbodyser_fixture.h"
#include <cstddef>

namespace physconst {
using namespace Moho;
using namespace gpg;
constexpr auto offset=offsetof(SPhysBody,mMass);
static_assert(offset+sizeof(BodyFields)==offsetof(SPhysBody,mAngularMomentum)+sizeof(Vector3));

static BodyFields Values(const SPhysBody& body) {
    BodyFields result(0);
    std::memcpy(&result,reinterpret_cast<const unsigned char*>(&body)+offset,sizeof result);
    return result;
}

struct Native {
    static inline RType* type=nullptr;
    static void Setup() {
        PHYS_RegisterBody();
        PHYS_RegisterBody();
        SER_RunHelpers();
        type=bptest::Describe<SPhysBody>();
        Check(type->mSerSaveConstructArgs && type->mSerLoadConstruct);
        SPhysConstants constants;
        SPhysBody tmp(&constants,{});
        Check(tmp.mConstants==&constants);
        floats::Print(Values(tmp));
        auto ref=REF_MakeDynamic(&tmp);
        Check(ref.mObj==&tmp && ref.mType==type && REF_UpcastStatic(ref,type).mObj==&tmp);
    }
    static void Save(FILE* f,const Data& d) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        auto k=std::make_unique<SPhysConstants>();
        std::memcpy(k.get(),d.params,sizeof d.params);
        if (d.i%7==0) k.reset();
        auto p=std::make_unique<SPhysBody>(k.get(),PhysBodyParameters{});
        BodyFields data(d.i);
        std::memcpy(reinterpret_cast<unsigned char*>(p.get())+offset,&data,sizeof data);
        if (d.i%3==0) a.Write(type,p.get(),nullptr);
        else type->mSerSave(&a,p.get(),0,nullptr);
        SerSaveConstructResult result;
        RRef owner{};
        type->mSerSaveConstructArgs(&a,p.get(),0,&owner,&result);
        Check(result.mState==kTrackUnowned && result.mSaveFields);
        if (d.i%11==0) p.reset();
        WritePhysBody(a,p,&owner);
        WritePhysConstants(a,k,nullptr);
    }
    static void Load(FILE* f,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        SPhysBody tmp(nullptr,{});
        tmp.mFallingMass=21; tmp.mVolume=22; tmp.mDragArea=23;
        if (i%3==0) a.Read(type,&tmp,nullptr);
        else type->mSerLoad(&a,&tmp,0,nullptr);
        Values(tmp).CheckLoaded(i,true);
        RRef owner{};
        auto* first=ReadPhysConstants(a,&owner);
        auto p=std::make_unique<SPhysBody>(nullptr,PhysBodyParameters{});
        ReadPhysBody(a,p,&owner);
        std::unique_ptr<SPhysConstants> k;
        ReadPhysConstants(a,k,nullptr);
        Check(k.get()==first && bool(k)==bool(i%7) && bool(p)==bool(i%11));
        if (p) {
            Check(p->mConstants==k.get());
            Values(*p).CheckLoaded(i,false);
        }
        if (k) floats::Print(*k);
    }
    static void Done() {}
};
} // namespace physconst

int main(int argc,char** argv) { return physconst::Cases<physconst::Native>(argc,argv); }
