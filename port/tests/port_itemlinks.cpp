#include "itemlinks_fixture.h"
#include "pointer_slot.h"
#include "../src/moho/AiItemLinks.h"
#include "../src/moho/ArchiveFields.h"

namespace itemlinks {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Item=AiSkirmishItem;
using List=std::vector<Item*>;

struct Native {
    Item bound[3];
    std::unique_ptr<Item> owned;
    List links;
    static void Register() {
        STRATEGY_RegisterItemLinks();
        SER_RunHelpers();
        Native d;
        bptest::TestPointerSlot(bptest::Describe<Item*>(),d.bound);
        bptest::Describe<List>();
    }
    static void Finish() {}
    void ListData(Sample d,bool fill) {
        auto* type=RTYPE_Of<List>()->IsIndexed();
        if (fill) {
            type->SetCount(&links,8);
            type->SetCount(&links,3);
            for (U j=0;j<3;++j) links[j]=&bound[j];
            links.insert(links.begin(),2,nullptr);
            type->SetCount(&links,7);
            Require(!links[1] && !links[6]);
            for (U j=0;j<3;++j) Require(links[j+2]==&bound[j]);
            type->SetCount(&links,d.Length());
        }
        Require(type->GetCount(&links)==int(d.Length()));
        for (U j=0;j<d.Length();++j) {
            auto ref=type->SubscriptIndex(&links,int(j));
            Require(ref.mObj==&links[j] && ref.mType==RTYPE_Of<Item*>());
            auto n=d.Pick(j);
            auto* item=n==4?owned.get():(n?&bound[n-1]:nullptr);
            if (fill) links[j]=item;
            Require(links[j]==item);
        }
    }
    template<class A> void Transfer(A& a,Sample d) {
        for (auto& x:bound) {
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(REF_MakeDynamic(&x));
            else a.PreRegisterOwned(REF_MakeDynamic(&x));
        }
        if (d.ListFirst()) Field(a,links);
        TransferOwned(a,owned);
        if (!d.ListFirst()) Field(a,links);
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        owned=std::make_unique<Item>();
        owned->mName=d.Data().Name();
        owned->mBaseName=d.Data().Base();
        owned->mPriority=d.Data().Priority();
        ListData(d,true);
        bptest::Lexical(RTYPE_Of<List>(),&links);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Transfer(a,d);
        Require(!a.mResets);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        owned.reset();
        links.assign(4,bound);
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,d);
        }
        Require(owned && owned->mPriority==d.Data().Priority());
        Require(owned->mName==d.Data().Name() && owned->mBaseName==d.Data().Base());
        ListData(d,false);
    }
};
} // namespace itemlinks
int main(int argc,char** argv) {
    try { return simarmy::Cases<itemlinks::Native>(argc>1?std::atoi(argv[1]):512,"itemlinks64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"itemlinks %s\n",e.what()); return 2; }
}
