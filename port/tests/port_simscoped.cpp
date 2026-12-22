#include "blueprint_types.h"
#include "../src/moho/AiConstructionUtility.h"
#include "../src/moho/AiMarker.h"
#include "../src/moho/AiSkirmishGlobalUtility.h"
#include "../src/moho/SimArchive.h"
#include "gpg/Archive.h"

namespace {
using namespace gpg;
using bptest::Check;

template<class T> void Probe(int n) {
    auto* type=bptest::Describe<std::unique_ptr<T>>();
    auto* target=RTYPE_Of<T>();
    auto* idx=type->IsIndexed();
    Check(idx && idx==type->IsPointer());
    for (int i=0;i<n;++i) {
        std::unique_ptr<T> value;
        if (i%3) value.reset(static_cast<T*>(target->NewRef().mObj));
        auto* object=value.get();
        idx->SetCount(&value,i%2);
        idx->AssignPointer(&value,nullptr);
        Check(value.get()==object && idx->GetCount(&value)==int(bool(object)));
        auto ref=idx->SubscriptIndex(&value,(i%7)-3);
        Check(ref.mObj==object && ref.mType==target);
        auto text=type->GetLexical({&value,type});
        Check(text==(object ? "["+target->GetLexical(ref)+"]":"NULL"));
        std::printf("%d/%s ",idx->GetCount(&value),ref.mType->GetName());
    }
    std::putchar('\n');
}
}

int main(int argc,char** argv) {
    int n=argc>1 ? std::atoi(argv[1]):256;
    Moho::SIM_RegisterArchive();
    Moho::SIM_RegisterArchive();
    SER_RunHelpers();
    Probe<Moho::AiSkirmishGlobalUtility>(n);
    Probe<Moho::AiConstructionUtility>(n);
    Probe<Moho::AiMarkerUtility>(n);
}
