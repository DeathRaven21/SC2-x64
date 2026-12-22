#include "baseindex_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiBaseArchive.h"
#include "../src/moho/AiSkirmishBase.h"
#include "../src/moho/AiSkirmishBaseState.h"

namespace baseindex {
using namespace Moho;
using namespace gpg;
using Base=AiSkirmishBase;
using Index=std::map<std::string,Base*>;
struct Native {
    static inline RType *indexType=nullptr,*ptr=nullptr;
    Base first,second;
    Index index;
    static void Register() {
        STRATEGY_RegisterBases();
        STRATEGY_RegisterBases();
        SER_RunHelpers();
        indexType=bptest::Describe<Index>();
        ptr=bptest::Describe<Base*>();
    }
    static void Finish() {}
    void Pointer(Base* value) {
        auto* idx=ptr->IsIndexed();
        Require(idx && ptr->IsPointer()==idx);
        Base* slot=nullptr;
        auto src=RPointerType<Base>::MakeRef(&value);
        Require(src.mObj==&value && src.mType==ptr && RPointerType<Base>::FromRef(src)==&value);
        TrackedPointerInfo info{};
        info.mObj=value;
        info.mType=RTYPE_Of<Base>();
        idx->AssignPointer(&slot,&info);
        Require(slot==value && idx->GetCount(&slot)==int(value!=nullptr));
        auto ref=idx->SubscriptIndex(&slot,0);
        Require(ref.mObj==value && ref.mType==info.mType);
        Lexical(ptr->GetLexical(src),value!=nullptr);
        using Place=RRef*(*)(RRef*,void*);
        using CopyPlace=RRef*(*)(RRef*,void*,RRef*);
        using Copy=RRef*(*)(RRef*,RRef*);
        reinterpret_cast<Place>(ptr->mFuncs[3])(&ref,&slot);
        Require(ref.mObj==&slot && ref.mType==ptr && slot==value);
        slot=nullptr;
        reinterpret_cast<CopyPlace>(ptr->mFuncs[4])(&ref,&slot,&src);
        Require(ref.mObj==&slot && ref.mType==ptr && slot==value);
        ref=ptr->NewRef();
        Require(ref.mObj && ref.mType==ptr);
        ref.Delete();
        reinterpret_cast<Copy>(ptr->mFuncs[1])(&ref,&src);
        Require(ref.mType==ptr && *static_cast<Base**>(ref.mObj)==value);
        ref.Delete();
    }
    void Write(FILE* f,U i) {
        Pointer(i%2 ? &first : nullptr);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&first));
        a.PreRegisterOwned(REF_MakeDynamic(&second));
        index=Entries(i,&first,&second,false);
        bptest::Lexical(indexType,&index);
        a.Write(indexType,&index,nullptr);
        a.WriteUInt(6);
        Base* values[]{&first,&second,nullptr,&first,&second,nullptr};
        for (U j=0;j<6;++j) {
            a.WriteString(DuplicateKey(j));
            a.WritePointer(REF_MakeDynamic(values[j]),kTrackUnowned,nullptr);
        }
    }
    void Read(FILE* f,U i) {
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegister(REF_MakeDynamic(&first));
        a.PreRegister(REF_MakeDynamic(&second));
        index["obsolete"]=&second;
        a.Read(indexType,&index,nullptr);
        Require(index==Entries(i,&first,&second,false));
        bptest::Lexical(indexType,&index);
        indexType->mSerLoad(&a,&index,1,nullptr);
        Require(index==Entries(i,&first,&second,true));
        bptest::Lexical(indexType,&index);
    }
};
} // namespace baseindex
int main(int argc,char** argv) {
    return simarmy::Cases<baseindex::Native>(argc>1?std::atoi(argv[1]):512,"baseindex64.tmp");
}
