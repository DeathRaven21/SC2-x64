#include "strategyitem_native.h"

namespace strategyitem {
struct Native : Data {
    static void Register() {
        STRATEGY_RegisterItems();
        STRATEGY_RegisterItems();
        SER_RunHelpers();
        bptest::Describe<Item>();
        bptest::Describe<Groups>();
    }
    static void Finish() { Require(!CAiBrain::InstanceCount()); }
    template<class A> void Transfer(A& a,std::unique_ptr<Item>& item,Plan d) {
        constexpr bool read=std::is_same_v<A,BinaryReadArchive>;
        spec.Bind(a);
        if constexpr (read) a.PreRegister(REF_MakeDynamic(&brain));
        else a.PreRegisterOwned(REF_MakeDynamic(&brain));
        if (!d.Mode()) TransferOwned(a,item);
        else if (d.Mode()==1) Field(a,*item);
        else if constexpr (read) RTYPE_Of<Item>()->mSerLoad(&a,item.get(),1,nullptr);
        else RTYPE_Of<Item>()->mSerSave(&a,item.get(),1,nullptr);
        auto* bp=const_cast<RAiSkirmishItemBlueprint*>(item->mBlueprint);
        if constexpr (read) bp=nullptr;
        TransferUnowned(a,bp);
        Require(bp==item->mBlueprint);
        Groups copy=read?Groups{{3,2},{1}}:item->mConditions;
        Field(a,copy);
        Require(copy==item->mConditions);
    }
    void Write(FILE* f,U i) {
        auto item=std::make_unique<Item>();
        Fill(*item,{i});
        bptest::Lexical(RTYPE_Of<Groups>(),&item->mConditions);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Transfer(a,item,{i});
    }
    void Read(FILE* f,U i) {
        std::unique_ptr<Item> item;
        if (Plan{i}.Mode()) {
            item=std::make_unique<Item>();
            Fill(*item,{i+93});
        }
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,item,{i});
        }
        Check(*item,{i});
    }
};
} // namespace strategyitem

int main(int argc,char** argv) {
    try { return simarmy::Cases<strategyitem::Native>(argc>1?std::atoi(argv[1]):512,"strategyitem64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"strategyitem %s\n",e.what()); return 2; }
}
