#include "blueprint_types.h"
#include "entattachser_fixture.h"
#include "../src/moho/EntityRecords.h"
#include "../src/moho/ArchiveFields.h"
#include "gpg/RVectorType.h"
#include "../src/moho/Unit.h"

namespace records {
using namespace Moho;
using Vector=std::vector<Entity*>;

struct Native {
    Unit actor;
    Entity plain;
    gpg::RType *attachment,*history,*vector,*pointer;
    const gpg::RIndexed* index;

    Native() {
        Unit::RegisterReflection();
        ENTITY_RegisterRecords();
        ENTITY_RegisterRecords();
        gpg::SER_RunHelpers();
        attachment=bptest::Describe<SEntAttachInfo>();
        history=bptest::Describe<PositionHistory>();
        vector=bptest::Describe<Vector>();
        auto* type=static_cast<gpg::RVectorType<Entity*>*>(vector);
        {
            auto copy=*type;
            copy.mBases.reserve(1);
            copy.mFields.reserve(1);
            gpg::RType* heap=new gpg::RVectorType<Entity*>(copy);
            heap->mFields.reserve(1);
            heap->mBases.reserve(1);
            delete heap;
        }
        pointer=gpg::RTYPE_Of<Entity*>();
        index=vector->IsIndexed();
        using Copy=gpg::RRef*(*)(gpg::RRef*,gpg::RRef*);
        using Place=gpg::RRef*(*)(gpg::RRef*,void*);
        using PlaceCopy=gpg::RRef*(*)(gpg::RRef*,void*,gpg::RRef*);
        using Drop=void(*)(void*);
        auto ref=history->NewRef();
        auto& p=*static_cast<PositionHistory*>(ref.mObj);
        Check(ref.mType==history);
        Default(p.poses,p.index);
        Sample sample(47);
        Assign(p,sample);
        gpg::RRef copied{},inplace{};
        reinterpret_cast<Copy>(history->mFuncs[1])(&copied,&ref);
        auto& q=*static_cast<PositionHistory*>(copied.mObj);
        sample.Expect(q.poses,q.index);
        alignas(PositionHistory) unsigned char buffer[sizeof(PositionHistory)];
        auto destroy=reinterpret_cast<Drop>(history->mFuncs[5]);
        reinterpret_cast<Place>(history->mFuncs[3])(&inplace,buffer);
        Check(inplace.mObj==buffer && inplace.mType==history);
        Default(buffer,static_cast<PositionHistory*>(inplace.mObj)->index);
        destroy(buffer);
        reinterpret_cast<PlaceCopy>(history->mFuncs[4])(&inplace,buffer,&copied);
        Check(inplace.mObj==buffer && inplace.mType==history);
        sample.Expect(buffer,static_cast<PositionHistory*>(inplace.mObj)->index);
        destroy(buffer);
        copied.Delete(); ref.Delete();
    }
    static void Assign(PositionHistory& h,const Sample& s) {
        std::memcpy(h.poses,s.poses,sizeof h.poses);
        h.index=s.index;
    }
    Entity* Object(U which) { return which==1 ? &actor:which==2 ? &plain:nullptr; }
    Entity*& At(Vector& v,U i) {
        auto ref=index->SubscriptIndex(&v,int(i));
        Check(ref.mObj==&v[i] && ref.mType==pointer);
        return v[i];
    }
    static void Snapshots(const Vector& src) {
        Vector dst(src);
        Check(dst==src && dst.capacity()==src.size());
        const Vector& alias=dst;
        dst=alias;
        Check(dst==src);
        const Vector empty;
        dst=empty;
        Check(dst.empty() && dst.capacity()==src.size());
        for (int pass=0;pass<3;++pass) {
            if (pass==1 && !dst.empty()) dst.pop_back();
            if (pass==2) Vector{}.swap(dst);
            dst=src;
            Check(dst==src && dst.capacity()==src.size());
        }
        if (src.size()>1) {
            Vector shorter(src.begin(),src.end()-1);
            dst=shorter;
            Check(dst==shorter && dst.capacity()==src.size());
        }
    }
    void Save(FILE* f,U count) {
        gpg::BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(gpg::REF_MakeDynamic(&actor));
        a.PreRegisterOwned(gpg::REF_MakeDynamic(&plain));
        Vector v;
        SEntAttachInfo link;
        for (U i=0;i<count;++i) {
            anires::sequence=i;
            Sample s(i);
            link.mParent.Set(Object(Target(i,0)));
            link.mParentBone=s.parentBone; link.mBone=s.bone;
            std::memcpy(&link.mOffset,s.offset,sizeof link.mOffset);
            a.Write(attachment,&link,nullptr);
            PositionHistory h;
            Assign(h,s);
            a.Write(history,&h,nullptr);
            index->SetCount(&v,Count(i));
            for (U j=0;j<Count(i);++j) At(v,j)=Object(Target(i,j));
            a.Write(vector,&v,nullptr);
            Snapshots(v);
            archive_fields::TransferUnowned(a,Object(Target(i,1)));
        }
    }
    void Load(FILE* f,U count) {
        gpg::BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(gpg::REF_MakeDynamic(&actor));
        a.PreRegister(gpg::REF_MakeDynamic(&plain));
        Vector v;
        SEntAttachInfo link;
        for (U i=0;i<count;++i) {
            anires::sequence=i;
            Sample s(i);
            a.Read(attachment,&link,nullptr);
            Check(link.mParent.Get()==Object(Target(i,0)));
            s.Expect(&link.mOffset,link.mParentBone,link.mBone);
            PositionHistory h;
            a.Read(history,&h,nullptr);
            s.Expect(h.poses,h.index);
            a.Read(vector,&v,nullptr);
            Entity* value=&plain;
            archive_fields::TransferUnowned(a,value);
            Check(value==Object(Target(i,1)));
            Check(index->GetCount(&v)==int(Count(i)));
            bptest::Lexical(vector,&v);
            for (U j=0;j<Count(i);++j) Check(At(v,j)==Object(Target(i,j)));
        }
    }
};
} // namespace records

int main(int argc,char** argv) {
    return anires::Run<records::Native>(argc>1 ? std::atoi(argv[1]) : 512,"entattachser64.tmp");
}
