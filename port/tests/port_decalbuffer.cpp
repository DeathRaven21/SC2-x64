#include "decalhandle_native.h"
#include "../src/moho/DecalBufferArchive.h"
#include "../src/moho/Sim.h"

namespace decalinfo {
using Buffer=CDecalBuffer;
struct Native {
    Sim sim;
    RType* type;
    Native() {
        DECAL_RegisterBufferArchive();
        DECAL_RegisterBufferArchive();
        SER_RunHelpers();
        type=bptest::Describe<Buffer>();
        auto ref=type->NewRef();
        auto& b=*static_cast<Buffer*>(ref.mObj);
        Check(!b.mSim && b.mHandles.Empty() && b.mExpires.empty());
        bool blocked=false;
        try { b.Update(); }
        catch (const std::logic_error&) { blocked=true; }
        Check(blocked);
        blocked=false;
        try { b.Add({}); }
        catch (const std::logic_error&) { blocked=true; }
        Check(blocked);
        ref.Delete();
        alignas(Buffer) unsigned char data[sizeof(Buffer)];
        reinterpret_cast<RRef*(*)(RRef*,void*)>(type->mFuncs[3])(&ref,data);
        Check(ref.mObj==data && ref.mType==type);
        reinterpret_cast<void(*)(void*)>(type->mFuncs[5])(data);
    }
    template<class A> void Transfer(A& a,Data d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        if constexpr (read) a.PreRegister(REF_MakeDynamic(&sim));
        else a.PreRegisterOwned(REF_MakeDynamic(&sim));
        auto b=std::make_unique<Buffer>();
        auto i=d.i;
        CDecalHandle* prior=nullptr;
        if (!read) {
            b->mSim=i%3 ? &sim:nullptr;
            for (U j=0;j<17;++j) Check(b->mIds.Allocate()==j);
            b->mIds.Release(2);
            b->mIds.Update();
            b->mIds.Release(4);
            b->mIds.Release(16);
            for (U j=0;j<d.Count();++j) {
                auto* handle=new CDecalHandle;
                handle->mInfo=Make(d,j);
                handle->mVisible=i*17+j;
                handle->mCreatedAt=int(i)-int(j);
                handle->mPublished=true;
                handle->MoveToTailOf(&b->mHandles);
            }
            b->mAdded.push_back(Make(d,2));
            b->mRemoved.push_back(i);
        } else if (i%7) {
            prior=new CDecalHandle;
            prior->MoveToTailOf(&b->mHandles);
        }
        if (i%7==0) {
            archive_fields::TransferOwned(a,b);
            std::unique_ptr<Buffer> empty;
            if (read) empty=std::make_unique<Buffer>();
            archive_fields::TransferOwned(a,empty);
            Check(!empty);
        } else if (i%7==1) archive_fields::Field(a,*b);
        else if constexpr (read) type->mSerLoad(&a,b.get(),0,nullptr);
        else type->mSerSave(&a,b.get(),0,nullptr);
        if (!read) {
            Check(b->mIds.mNextId==17 && b->mAdded.size()==1 && b->mRemoved.size()==1);
            return;
        }
        Check(b && b->mSim==(i%3 ? &sim:nullptr) && b->mIds.mNextId==16);
        Check(b->mIds.Allocate()==2 && b->mIds.Allocate()==4 && b->mIds.Allocate()==16);
        Check(b->mAdded.empty() && b->mRemoved.empty());
        auto* link=b->mHandles.mNext;
        if (prior) {
            Check(link==prior);
            link=link->mNext;
        }
        std::map<U,std::set<CDecalHandle*>> buckets;
        for (U j=0;j<d.Count();++j) {
            Check(link!=&b->mHandles);
            auto& item=*static_cast<CDecalHandle*>(link);
            Verify(item.mInfo,d,j);
            Check(item.mVisible==i*17+j && item.mCreatedAt==int(i)-int(j) && !item.mPublished);
            if (auto expires=item.mInfo.mExpires) buckets[expires].insert(&item);
            link=link->mNext;
        }
        Check(link==&b->mHandles && buckets==b->mExpires);
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
            Check(!a.mResets && !CDecalHandle::InstanceCount());
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,{i});
            Check(!CDecalHandle::InstanceCount());
        }
    }
};
} // namespace decalinfo
int main(int argc,char** argv) {
    return anires::Run<decalinfo::Native>(argc>1?std::atoi(argv[1]):512,"decalbuffer64.tmp");
}
