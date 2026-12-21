#include "eventlinks_fixture.h"
#include "pointer_slot.h"
#include "../src/moho/AiEventLinks.h"
#include "../src/moho/ArchiveFields.h"

namespace eventlinks {
using namespace Moho;
using namespace gpg;
using archive_fields::Field;
using Event=AiSkirmishEvent;
using Response=AiSkirmishResponse;

struct Native {
    Event events[3];
    Response responses[3];
    SkirmishEventLinks links;
    static void Register() {
        STRATEGY_RegisterEventLinks();
        STRATEGY_RegisterEventLinks();
        SER_RunHelpers();
        bptest::Describe<Event>();
        bptest::Describe<Response>();
        Native d;
        bptest::TestPointerSlot(bptest::Describe<Event*>(),d.events);
        bptest::TestPointerSlot(bptest::Describe<Response*>(),d.responses);
        bptest::Describe<std::vector<Event*>>();
        bptest::Describe<std::vector<Response*>>();
        bptest::Describe<SkirmishEventLinks>();
    }
    static void Finish() {}
    void Bind(BinaryWriteArchive& a) {
        for (auto& x:events) a.PreRegisterOwned(REF_MakeDynamic(&x));
        for (auto& x:responses) a.PreRegisterOwned(REF_MakeDynamic(&x));
    }
    void Bind(BinaryReadArchive& a) {
        for (auto& x:events) a.PreRegister(REF_MakeDynamic(&x));
        for (auto& x:responses) a.PreRegister(REF_MakeDynamic(&x));
    }
    template<class T> std::vector<T*> List(T* p,Sample d,U n) {
        std::vector<T*> out;
        auto* idx=RTYPE_Of<decltype(out)>()->IsIndexed();
        if (d.i%3==1) idx->SetCount(&out,14);
        idx->SetCount(&out,d.Length(n));
        Require(idx->GetCount(&out)==int(d.Length(n)));
        for (U k=0;k<out.size();++k) {
            auto ref=idx->SubscriptIndex(&out,k);
            Require(ref.mObj==&out[k] && ref.mType==RTYPE_Of<T*>());
            U j=d.Pick(n,k);
            *static_cast<T**>(ref.mObj)=j?p+j-1:nullptr;
        }
        return out;
    }
    void Seed(Sample d) {
        auto file=std::shared_ptr<FILE>(std::tmpfile(),std::fclose);
        Require(bool(file));
        {
            BinaryWriteArchive a(file);
            Bind(a);
            a.WriteUInt(d.Count());
            for (U n=0;n<d.Count();++n) {
                auto v=List(events,d,n);
                a.WriteInt(d.Key(n));
                Field(a,v);
            }
        }
        std::rewind(file.get());
        BinaryReadArchive a(file);
        Bind(a);
        RTYPE_Of<SkirmishEventLinks>()->mSerLoad(&a,&links,1,nullptr);
    }
    void Check(Sample d,std::vector<Event*>& e,std::vector<Response*>& r) {
        Require(e==List(events,d,13) && r==List(responses,d,15));
        Require(links.size()==d.Index().size());
        for (auto& pair:d.Index()) Require(links.at(pair.first)==List(events,d,pair.second));
        bptest::Lexical(RTYPE_Of<SkirmishEventLinks>(),&links);
        bptest::Lexical(RTYPE_Of<std::vector<Event*>>(),&e);
        bptest::Lexical(RTYPE_Of<std::vector<Response*>>(),&r);
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        Seed(d);
        auto e=List(events,d,13);
        auto r=List(responses,d,15);
        Check(d,e,r);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        Field(a,links);
        Field(a,e);
        Field(a,r);
    }
    void Read(FILE* f,U i) {
        Seed({i+5});
        auto e=List(events,{i+3},13);
        auto r=List(responses,{i+3},15);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Bind(a);
        Field(a,links);
        Field(a,e);
        Field(a,r);
        Check({i},e,r);
    }
};
} // namespace eventlinks
int main(int argc,char** argv) {
    try { return simarmy::Cases<eventlinks::Native>(argc>1 ? std::atoi(argv[1]):512,"eventlinks64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"eventlinks %s\n",e.what()); return 2; }
}
