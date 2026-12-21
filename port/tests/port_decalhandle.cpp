#include "decalhandle_native.h"

namespace decalinfo {
using Handle=CDecalHandle;
struct Native : Script {
    RType *type,*ptr;
    Native() {
        DECAL_RegisterHandleArchive();
        DECAL_RegisterHandleArchive();
        SER_RunHelpers();
        type=bptest::Describe<Handle>();
        ptr=bptest::Describe<Handle*>();
        Handle live;
        Pointer(nullptr);
        Pointer(&live);
    }
    void Pointer(Handle* target) {
        using Ptr=RPointerType<Handle>;
        auto* index=ptr->IsPointer();
        auto ref=Ptr::MakeRef(&target);
        Check(index && index==ptr->IsIndexed() && index->GetCount(&target)==int(bool(target)));
        auto inner=index->SubscriptIndex(&target,0);
        Check(inner.mObj==target && inner.mType==type);
        auto text=ptr->GetLexical(ref);
        Check(target ? text.front()=='[' && text.back()==']' : text=="NULL");
        TrackedPointerInfo info{target,type,{},kTrackUnowned};
        Handle* tmp=nullptr;
        index->AssignPointer(&tmp,&info);
        Check(tmp==target);
        auto out=ptr->NewRef();
        Check(out.mType==ptr && out.mObj);
        out.Delete();
        reinterpret_cast<RRef*(*)(RRef*,RRef*)>(ptr->mFuncs[1])(&out,&ref);
        Check(*Ptr::FromRef(out)==target);
        out.Delete();
        reinterpret_cast<RRef*(*)(RRef*,void*)>(ptr->mFuncs[3])(&out,&tmp);
        Check(out.mObj==&tmp && tmp==target);
        tmp=nullptr;
        reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(ptr->mFuncs[4])(&out,&tmp,&ref);
        Check(out.mObj==&tmp && tmp==target);
    }
    template<class A> void Transfer(A& a,U i) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        Kore::LuaArchive session(a,L);
        auto p=std::make_unique<Handle>();
        if (i%3) Attach(*p,read ? 0:i);
        if (!read) {
            p->mInfo=Make({i},2);
            p->mVisible=i*0x933713cu;
            p->mCreatedAt=17-int(i);
        }
        p->mPublished=true;
        if (i%6==0) {
            archive_fields::TransferOwned(a,p);
            std::unique_ptr<Handle> empty;
            if (read) empty=std::make_unique<Handle>();
            archive_fields::TransferOwned(a,empty);
            Check(p && !empty);
        } else if (i%6==1) archive_fields::Field(a,*p);
        else if constexpr (read) type->mSerLoad(&a,p.get(),0,nullptr);
        else type->mSerSave(&a,p.get(),0,nullptr);
        if (read) {
            CheckTable(*p,i,i%3!=0);
            Verify(p->mInfo,{i},2);
            Check(p->mVisible==i*0x933713cu && p->mCreatedAt==17-int(i));
            Check(p->mPublished==(i%6!=0));
        }
        Check(!lua_gettop(L));
    }
    void Save(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,i);
            Check(!a.mResets && !Handle::InstanceCount());
        }
    }
    void Load(FILE* f,U n) {
        for (U i=0;i<n;++i) {
            anires::sequence=i;
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,i);
            Check(!Handle::InstanceCount());
        }
    }
};
} // namespace decalinfo
int main(int argc,char** argv) {
    return anires::Run<decalinfo::Native>(argc>1?std::atoi(argv[1]):512,"decalhandle64.tmp");
}
