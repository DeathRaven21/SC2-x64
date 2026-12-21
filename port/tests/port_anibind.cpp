#include "../src/moho/BuilderArm.h"
#include "../src/moho/AniPose.h"
#include "blueprint_types.h"
#include "anibind_fixture.h"

namespace anibind {
using namespace Moho;
using namespace gpg;
using Ptr=RPointerType<IAniManipulator>;
using Vec=fastvector<SAniManipBinding>;
using Item=SAniManipBinding;
static RType *element,*vectorType,*ptr;
static const RIndexed* indexType;
struct Native {
    fastvector_n<Item,2> data;
    CAniPose pose;
    static void Init() {
        ANIBINDING_RegisterReflection();
        ANIBINDING_RegisterReflection();
        SER_RunHelpers();
        element=bptest::Describe<Item>();
        vectorType=bptest::Describe<Vec>();
        indexType=vectorType->IsIndexed();
        ptr=bptest::Describe<IAniManipulator*>();
        Check(indexType && element->mVersion==2 && ptr==Ptr::Get());
        Pointer(false);Pointer(true);
    }
    static void Finish() { Check(!CScriptEvent::InstanceCount()); }
    static void Pointer(bool valid) {
        CBuilderArmManipulator arm;
        IAniManipulator* p=valid?&arm:nullptr;
        RRef ref=Ptr::MakeRef(&p);
        Check(ref.mObj==&p && ref.mType==ptr && Ptr::FromRef(ref)==&p);
        auto text=ptr->GetLexical(ref);
        Check(valid?text.front()=='[' && text.back()==']':text=="NULL");
        auto* index=ptr->IsPointer();
        Check(index==ptr->IsIndexed() && index->GetCount(&p)==valid);
        auto target=index->SubscriptIndex(&p,0);
        Check(target.mObj==p && target.mType==(valid?RTYPE_Of<CBuilderArmManipulator>():RTYPE_Of<IAniManipulator>()));
        TrackedPointerInfo info;
        info.mObj=target.mObj;info.mType=target.mType;
        IAniManipulator* slot=&arm;
        index->AssignPointer(&slot,&info);
        Check(slot==p);
        auto copy=reinterpret_cast<RRef*(*)(RRef*,RRef*)>(ptr->mFuncs[1]);
        auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(ptr->mFuncs[3]);
        auto copyPlace=reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(ptr->mFuncs[4]);
        auto temp=ptr->NewRef();
        Check(temp.mObj && temp.mType==ptr);
        temp.Delete();
        Check(copy(&temp,&ref)==&temp && temp.mType==ptr && *static_cast<IAniManipulator**>(temp.mObj)==p);
        temp.Delete();
        slot=&arm;
        Check(place(&temp,&slot)==&temp && temp.mObj==&slot && slot==&arm);
        Check(copyPlace(&temp,&slot,&ref)==&temp && temp.mObj==&slot && slot==p);
        Check(copyPlace(&temp,nullptr,&ref)==&temp && !temp.mObj && temp.mType==ptr);
    }
    void Populate(const Sample& s) {
        indexType->SetCount(&data,s.n);
        Check(indexType->GetCount(&data)==int(s.n));
        for (U j=0;j<s.n;++j) {
            RRef ref=indexType->SubscriptIndex(&data,j);
            Check(ref.mObj==data.begin()+j && ref.mType==element);
            Check(data[j].index==-1 && !data[j].flags && !data[j].extra);
            auto x=s.At(j);
            data[j]={x.index,x.flags,x.extra};
        }
        bptest::Lexical(vectorType,&data);
        if (s.k&4) data.reserve(s.n+7);
        U i=s.n?(s.seed>>9)%s.n:0;
        Item fill[3]{{-1,4,-2},{123,2,-12},{234,0,35}};
        data.InsertRange(data.begin()+i,fill,fill+3);
        data.EraseRange(data.begin()+i,data.begin()+i+2);
        data.InsertRange(data.end(),fill+1,fill+2);
        Emit(data.size()); Emit(data.capacity());
    }
    void Save(FILE* f,const Sample& s) {
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&pose));
        if (s.k&1) a.Write(vectorType,&data,nullptr);
        else vectorType->mSerSave(&a,&data,1,nullptr);
        Item x=data[s.k%data.size()];
        element->mSerSave(&a,&x,s.k%4,nullptr);
        a.Write(element,&x,nullptr);
        a.WriteUShort(x.flags);
        // Old records can contain a real pose reference in the retired slot.
        RRef owner{};
        a.WritePointer(REF_MakeDynamic(&pose),kTrackUnowned,&owner);
        a.WriteInt(x.index);a.WriteUShort(x.flags);a.WriteShort(x.extra);
    }
    void Load(FILE* f,const Sample& s) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_MakeDynamic(&pose));
        fastvector_n<Item,2> got;
        if (s.k&2) indexType->SetCount(&got,24);
        if (s.k&1) a.Read(vectorType,&got,nullptr);
        else vectorType->mSerLoad(&a,&got,1,nullptr);
        Check(got.size()==data.size() && !std::memcmp(data.begin(),got.begin(),got.size()*8));
        Emit(got.capacity());
        auto& v=data[s.k%data.size()];
        Item x{},y{},z{};
        element->mSerLoad(&a,&x,s.k%4,nullptr);
        a.Read(element,&y,nullptr);
        unsigned short flags{};
        a.ReadUShort(&flags);
        element->mSerLoad(&a,&z,1,nullptr);
        Check(flags==v.flags && !std::memcmp(&x,&v,8) && !std::memcmp(&y,&v,8) && !std::memcmp(&z,&v,8));
    }
};
} // namespace anibind
int main(int argc,char** argv) { return anibind::Run<anibind::Native>(argc,argv,"anibind64.tmp"); }
