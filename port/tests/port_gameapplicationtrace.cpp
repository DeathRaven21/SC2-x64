#include "GameApplicationTrace.h"
#include "gameapplicationtrace_fixture.h"
#include <memory>

namespace apptrace {
using Moho::GameApplicationTrace;
struct Native {
    std::unique_ptr<GameApplicationTrace> owner;
    std::unique_ptr<Moho::GameApplicationSites> sites;
    void Insert(U id) {
        if (!sites) sites=std::make_unique<Moho::GameApplicationSites>();
        bool inserted=sites->Insert(id);
        Entry(id,inserted,U(sites->Entries().size()),sites->BucketCount(),sites->Load());
    }
    bool closed=true;
    void Reset() {
        sites.reset();
        owner.reset();
        Check(closed);
        GameApplicationTrace::Services services;
        services.open=Open;
        services.frequency=Frequency;
        services.now=Now;
        services.thread=Thread;
        services.capture=Capture;
        services.resolve=[](U id,Moho::StackSymbol& symbol) {
            if (!(id&3)) return false;
            symbol.name=Name(id);
            symbol.displacement=Displacement(id);
            if (id&2) symbol.file="(Unknown)";
            else {
                symbol.file=Source(id);
                symbol.line=Line(id);
                symbol.lineOffset=Offset(id);
            }
            return true;
        };
        services.write=[this](const void* p,std::size_t n) {
            Append(p,n);
            if (nested) {
                nested=false;
                Event(1,444,7);
            }
        };
        services.close=[this] { Check(!closed);closed=true; };
        owner=std::make_unique<GameApplicationTrace>(std::move(services));
        closed=!owner->Open("test-memory");
        Check(closed==((trial/32)%5==1));
    }
    void Event(U op,U bytes,U id) { owner->Record(op,bytes,id); }
    void Inspect(U key,bool full) {
        const auto& table=owner->Sites();
        std::printf(" %u.%zu.%u",table.BucketCount(),table.Entries().size(),table.Bucket(key));
        if (full) for (U id:table.Entries()) std::printf(" %x",id);
    }
    ~Native() { owner.reset();Check(closed); }
};
} // namespace apptrace
int main(int argc,char** argv) { return apptrace::Run<apptrace::Native>(argc,argv); }
