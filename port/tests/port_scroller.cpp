#include "blueprint_types.h"
#include <stdexcept>
#include "scroller_fixture.h"
#include "../src/moho/TextureScroller.h"
#include "../src/moho/Unit.h"

namespace scrollers {
using namespace Moho;
using namespace gpg;
using Items=std::vector<SScroller>;
static_assert(sizeof(SScroller)==sizeof(Record));

static void Storage() {
    CTextureScroller t;
    for (U count:{0u,1u,2u,17u,64u}) {
        t.Reserve(count);
        Check(t.mScrollers.empty() && t.mScrollers.capacity()==count);
        Items{}.swap(t.mScrollers);
        Check(!t.mScrollers.capacity());
    }
    for (U i=0;i<64;++i) {
        SScroller record;
        record.mIndex=(17*i)%47;
        t.Add(record);
        std::printf(" %u.%u",U(t.mScrollers.size()),U(t.mScrollers.capacity()));
    }
    std::puts("");
    try {
        t.Reserve(0xffffffffu/44+1);
        Check(false);
    } catch (const std::length_error& e) {
        Check(!std::strcmp(e.what(),"vector<T> too long"));
    }
}
struct Native {
    Unit unit;
    Entity actor;
    CTextureScroller controller;
    RType *record,*type,*vector;
    const RIndexed* index;
    Native() {
        Unit::RegisterReflection();
        TEXTURE_RegisterScroller();
        TEXTURE_RegisterScroller();
        SER_RunHelpers();
        bptest::Describe<EScrollType>();
        bptest::Describe<EUVRType>();
        record=bptest::Describe<SScroller>();
        type=bptest::Describe<CTextureScroller>();
        vector=bptest::Describe<Items>();
        index=vector->IsIndexed();
        for (auto* t:{RTYPE_Of<EScrollType>(),RTYPE_Of<EUVRType>()}) {
            auto* e=static_cast<REnumType*>(t);
            std::printf("%s",e->mPrefix);
            for (auto& v:e->mEnums) std::printf(" %d:%s",v.mValue,v.mName);
            std::puts("");
        }
        auto ref=type->NewRef();
        Check(ref.mType==type && !static_cast<CTextureScroller*>(ref.mObj)->mEntity);
        ref.Delete();
        alignas(CTextureScroller) unsigned char storage[sizeof(CTextureScroller)];
        auto ctor=reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3]);
        auto dtor=reinterpret_cast<void(*)(void*)>(type->mFuncs[5]);
        ctor(&ref,storage);
        Check(ref.mType==type && ref.mObj==storage);
        dtor(storage);
    }
    Entity* Object(U i) { return i%9==0 ? nullptr : (i%2 ? &unit : &actor); }
    void Save(FILE* f,U n) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&unit));
        a.PreRegisterOwned(REF_MakeDynamic(&actor));
        auto& v=controller.mScrollers;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            index->SetCount(&v,0);
            index->SetCount(&v,Count(i));
            controller.mEntity=Object(i);
            for (U j=0;j<Count(i);++j) {
                auto ref=index->SubscriptIndex(&v,int(j));
                Check(ref.mType==record && ref.mObj==&v[j]);
                Record().Expect(ref.mObj);
                Record r(i,j);
                std::memcpy(ref.mObj,&r,41);
            }
            a.Write(type,&controller,nullptr);
            if (i<8 && !v.empty()) {
                auto item=v[0];
                a.Write(RTYPE_Of<EScrollType>(),&item.mType,nullptr);
                a.Write(RTYPE_Of<EUVRType>(),&item.mAxis,nullptr);
                a.Write(record,&item,nullptr);
                a.Write(vector,&v,nullptr);
                type->mSerSave(&a,&controller,0,nullptr);
            }
        }
    }
    void Load(FILE* f,U n) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_MakeDynamic(&unit));
        a.PreRegister(REF_MakeDynamic(&actor));
        auto& v=controller.mScrollers;
        Items assigned;
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            a.Read(type,&controller,nullptr);
            if (i<8 && Count(i)) {
                SScroller item;
                a.Read(RTYPE_Of<EScrollType>(),&item.mType,nullptr);
                a.Read(RTYPE_Of<EUVRType>(),&item.mAxis,nullptr);
                Check(v[0].mType==item.mType && v[0].mAxis==item.mAxis);
                a.Read(record,&item,nullptr);
                Record(i,0).Expect(&item);
                a.Read(vector,&v,nullptr);
                Check(v.size()==Count(i));
                type->mSerLoad(&a,&controller,0,nullptr);
            }
            Items copy=v;
            assigned=copy;
            Check(assigned.size()==Count(i) && assigned.capacity()>=Count(i));
            U j=0;
            for (auto& r:assigned) Record(i,j++).Expect(&r);
            copy.clear();
            Check(copy.empty());
            Check(controller.mEntity==Object(i) && index->GetCount(&v)==int(Count(i)));
            bptest::Lexical(vector,&v);
            for (U j=0;j<Count(i);++j) Record(i,j).Expect(&v[j]);
            if (!controller.mEntity) controller.mEntity=&actor;
            Exercise(*this,i);
        }
    }
    void Add(const Record& r) {
        SScroller s;
        std::memcpy(&s,&r,41);
        controller.Add(s);
    }
    void Remove(U i) { controller.Remove(i); }
    void Setup(U i,const Poses& poses) {
        auto& e=*controller.mEntity;
        auto& data=e.mVariable;
        data.mUVManipulators.resize(0,{});
        std::memcpy(&data.mTransform28,poses.pose[0],28);
        std::memcpy(&data.mTransform44,poses.pose[1],28);
        auto channel=EUVRType(i%5);
        SetUV(e,i%7,channel,1.5f);
        AddUV(e,i%7,channel,-3.25f);
        SetPreviousUV(e,i%7,channel,2.f);
        if (i%3) RestoreUV(e,i%7,channel);
    }
    void Step() { controller.Tick(); }
    void State() {
        for (auto& r:controller.mScrollers) Trace(&r,41);
        auto& v=controller.mEntity->mVariable.mUVManipulators;
        Trace(v.begin(),U(v.size()*28));
    }
};
} // namespace scrollers
int main(int argc,char** argv) {
    scrollers::Storage();
    return anires::Run<scrollers::Native>(argc>1 ? std::atoi(argv[1]) : 512,"scroller64.tmp");
}
