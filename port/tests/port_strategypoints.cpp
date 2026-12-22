#include "blueprint_types.h"
#include "strategypoints_fixture.h"
#include "../src/moho/AiStrategyPoints.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/ArchiveFields.h"

namespace strategypoints {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Intel=AiSkirmishIntelData;
using Eval=AiSkirmishStrategicManager::AttackTarget;
using Scouts=std::vector<Intel>;
using Targets=std::vector<Eval>;

template<class T> T& At(std::vector<T>& v,U i) {
    auto ref=RTYPE_Of<std::vector<T>>()->IsIndexed()->SubscriptIndex(&v,i);
    Require(ref.mObj==&v[i] && ref.mType==RTYPE_Of<T>());
    return v[i];
}

struct Native {
    static void Register() {
        STRATEGY_RegisterPoints();
        STRATEGY_RegisterPoints();
        SER_RunHelpers();
        bptest::Describe<Intel>();
        bptest::Describe<Eval>();
        bptest::Describe<Scouts>();
        bptest::Describe<Targets>();
    }
    static void Finish() {}
    long payloadSize=0;
    void Write(FILE* file,U i) {
        Sample d{i};
        Scouts v(5);
        Targets w(6);
        RTYPE_Of<Scouts>()->IsIndexed()->SetCount(&v,d.IntelCount());
        RTYPE_Of<Targets>()->IsIndexed()->SetCount(&w,d.Count());
        for (U j=0;j<d.IntelCount();++j) d.FillIntel(At(v,j),j,true);
        for (U j=0;j<d.Count();++j) d.Fill(At(w,j),j,true);
        bptest::Lexical(RTYPE_Of<Scouts>(),&v);
        bptest::Lexical(RTYPE_Of<Targets>(),&w);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Field(a,v);
        Field(a,w);
        Intel x{};
        Eval y{};
        d.FillIntel(x,45);
        d.Fill(y,47);
        Field(a,x);
        if (i%3==2) RTYPE_Of<Eval>()->mSerSave(&a,&y,1,nullptr);
        else Field(a,y);
        Require(!a.mResets);
        payloadSize=std::ftell(file);
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        d.RestorePayload(file,payloadSize);
        Scouts v(3);
        Targets w(2);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Field(a,v);
        Field(a,w);
        Scouts otherV;
        Targets otherW;
        v.swap(otherV);
        w.swap(otherW);
        Require(v.empty() && w.empty());
        otherV.swap(v);
        otherW.swap(w);
        Require(RTYPE_Of<Scouts>()->IsIndexed()->GetCount(&v)==int(d.IntelCount()));
        Require(RTYPE_Of<Targets>()->IsIndexed()->GetCount(&w)==int(d.Count()));
        for (U j=0;j<d.IntelCount();++j) {
            auto& p=At(v,j);
            Require(p.GetDerivedObjectRef().mObj==&p && p.GetClass()==RTYPE_Of<Intel>());
            d.CheckIntel(p,j,true);
        }
        for (U j=0;j<d.Count();++j) d.Check(At(w,j),j,true);
        Intel x{};
        Eval y{};
        Field(a,x);
        if (i%3==2) RTYPE_Of<Eval>()->mSerLoad(&a,&y,1,nullptr);
        else Field(a,y);
        for (Intel* p:{static_cast<Intel*>(nullptr),&x}) {
            auto ref=REF_MakeDynamic(p);
            Require(ref.mObj==p && ref.mType==RTYPE_Of<Intel>());
        }
        for (Eval* p:{static_cast<Eval*>(nullptr),&y}) {
            auto ref=REF_MakeDynamic(p);
            Require(ref.mObj==p && ref.mType==RTYPE_Of<Eval>());
        }
        d.CheckIntel(x,45);
        d.Check(y,47);
    }
};
} // namespace strategypoints
int main(int argc,char** argv) {
    try { return simarmy::Cases<strategypoints::Native>(argc>1 ? std::atoi(argv[1]):512,"strategypoints64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"strategypoints %s\n",e.what()); return 2; }
}
