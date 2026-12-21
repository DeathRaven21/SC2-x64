#include "blueprint_types.h"
#include "conditionitem_native.h"
#include "neuralser_native.h"

namespace conditionitem {
using Links=std::vector<AiConditionItem*>;
struct Native {
    Catalog catalog;
    static void Register() {
        CONDITION_RegisterItems();
        SER_RunHelpers();
        auto* t=bptest::Describe<AiConditionItem>();
        bptest::Describe<AiConditionItem*>();
        bptest::Describe<Links>();
        auto ref=t->NewRef();
        Require(ref.mObj && ref.mType==t);
        ref.Delete();
        alignas(AiConditionItem) unsigned char buf[sizeof(AiConditionItem)];
        auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
        place(&ref,buf);
        Require(ref.mObj==buf && ref.mType==t);
        reinterpret_cast<void(*)(void*)>(t->mFuncs[5])(buf);
        AiConditionItem obj;
        neuralser::Pointer(&obj);
        neuralser::Pointer<AiConditionItem>(nullptr);
    }
    static void Finish() { Require(!RBlueprint::InstanceCount()); }
    void Write(FILE* f,U i) {
        Entry d{i};
        AiConditionItem local;
        auto owned=std::make_unique<AiConditionItem>();
        catalog.Fill(local,d);
        catalog.Fill(*owned,Entry{i+13});
        auto* bp=const_cast<RAiSkirmishItemBlueprint*>(local.mItem);
        auto ref=REF_MakeDynamic(bp);
        Require(ref.mObj==bp && ref.mType==RTYPE_Of<RAiSkirmishItemBlueprint>());
        Require(REF_UpcastStatic(REF_MakeDynamic(&local),local.GetClass()).mObj==&local);
        AiConditionItem* p[]{nullptr,&local,owned.get()};
        Links list;
        auto* indexed=RTYPE_Of<Links>()->IsIndexed();
        indexed->SetCount(&list,d.Count()+5);
        indexed->SetCount(&list,d.Count());
        for (U n=0;n<d.Count();++n) {
            auto slot=indexed->SubscriptIndex(&list,n);
            Require(slot.mObj==&list[n] && slot.mType==RTYPE_Of<AiConditionItem*>());
            list[n]=p[d.Pick(n)];
        }
        bptest::Lexical(RTYPE_Of<Links>(),&list);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        catalog.Bind(a);
        a.PreRegisterOwned(REF_MakeDynamic(&local));
        if (i%4) local.GetClass()->mSerSave(&a,&local,1,nullptr);
        else Field(a,local);
        TransferOwned(a,owned);
        Field(a,list);
        TransferUnowned(a,p[d.Pick(4)]);
        TransferUnowned(a,bp);
        Require(!a.mResets);
    }
    void Read(FILE* f,U i) {
        Entry d{i};
        AiConditionItem local;
        std::unique_ptr<AiConditionItem> owned;
        AiConditionItem* slot=nullptr;
        RAiSkirmishItemBlueprint* bp=nullptr;
        Links list(6);
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            catalog.Bind(a);
            a.PreRegister(REF_MakeDynamic(&local));
            if (i%4) local.GetClass()->mSerLoad(&a,&local,1,nullptr);
            else Field(a,local);
            TransferOwned(a,owned);
            Field(a,list);
            TransferUnowned(a,slot);
            TransferUnowned(a,bp);
        }
        Require(owned!=nullptr);
        catalog.Check(local,d);
        catalog.Check(*owned,Entry{i+13});
        AiConditionItem* p[]{nullptr,&local,owned.get()};
        Require(RTYPE_Of<Links>()->IsIndexed()->GetCount(&list)==int(d.Count()));
        for (U n=0;n<d.Count();++n) Require(list[n]==p[d.Pick(n)]);
        Require(slot==p[d.Pick(4)] && bp==local.mItem);
    }
};
} // namespace conditionitem
int main(int argc,char** argv) {
    try { return simarmy::Cases<conditionitem::Native>(argc>1 ? std::atoi(argv[1]):512,"conditionitem64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"conditionitem %s\n",e.what()); return 2; }
}
