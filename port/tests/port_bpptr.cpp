#include "../src/moho/BlueprintPointer.h"
#include "../src/moho/SkirmishBlueprint.h"
#include "blueprint_catalog.h"
#include "bpptr_fixture.h"

namespace bpptrtest {
using namespace Moho;
using namespace gpg;
using Pointer=RPointerType<RBlueprint>;
void Run(U count) {
    SKIRMISH_RegisterReflection();
    SER_RunHelpers();
    const char* storage=EntityCategoryStorageName();
    Check(storage==EntityCategoryStorageName());
    auto* t=BlueprintPointerType();
    Check(t==BlueprintPointerType() && t==RTYPE_Of<RBlueprint*>() && t->mSize==sizeof(RBlueprint*));
    Check(t->mUnk60 && !t->mSerSave && !t->mSerLoad && !t->mFuncs[5]);
    Check(RTYPE_FindNamed(t->GetName())==t);
    auto* idx=t->IsPointer();
    Check(idx && idx==t->IsIndexed());
    std::printf("%s %s %d\n",storage,t->GetName(),t->mVersion);
    auto copy=reinterpret_cast<RRef*(*)(RRef*,RRef*)>(t->mFuncs[1]);
    auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
    auto copyPlace=reinterpret_cast<RRef*(*)(RRef*,void*,RRef*)>(t->mFuncs[4]);
    catalogtest::Rules rules;
    RAiSkirmishItemBlueprint item("id",&rules);
    RAiSkirmishEngineerBlueprint engineer("eng",&rules);
    for (U i=0;i<count;++i) {
        RBlueprint* p=i%3==0 ? nullptr:i%3==1 ? &item:&engineer;
        auto ref=Pointer::MakeRef(&p);
        Check(ref.mObj==&p && ref.mType==t && Pointer::FromRef(ref)==&p);
        Print(t->GetLexical(ref),p);
        Check(idx->GetCount(&p)==int(p!=nullptr));
        auto target=idx->SubscriptIndex(&p,0);
        Check(target.mObj==p && target.mType==(p ? p->GetClass():RTYPE_Of<RBlueprint>()));
        TrackedPointerInfo source;
        source.mObj=target.mObj;
        source.mType=target.mType;
        RBlueprint* slot=&engineer;
        idx->AssignPointer(&slot,&source);
        Check(slot==p);
        source.mObj=&rules;
        source.mType=RTYPE_Of<RRuleGameRules>();
        idx->AssignPointer(&slot,&source);
        Check(!slot);
        RRef out=t->NewRef();
        Check(out.mObj && out.mType==t);
        out.Delete();
        Check(copy(&out,&ref)==&out && out.mType==t && *static_cast<RBlueprint**>(out.mObj)==p);
        out.Delete();
        slot=&item;
        Check(place(&out,&slot)==&out && out.mObj==&slot && out.mType==t && slot==&item);
        Check(copyPlace(&out,&slot,&ref)==&out && out.mObj==&slot && out.mType==t && slot==p);
        Check(copyPlace(&out,nullptr,&ref)==&out && !out.mObj && out.mType==t);
    }
}
} // namespace bpptrtest

int main(int argc,char** argv) { bpptrtest::Run(argc>1 ? std::atoi(argv[1]):256); }
