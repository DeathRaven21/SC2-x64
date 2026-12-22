#include "blueprint_types.h"
#include <iterator>
#include "strategymaps_fixture.h"
#include "../src/moho/AiStrategyMaps.h"
#include "../src/moho/ArchiveFields.h"

namespace strategymaps {
using namespace Moho;
using namespace gpg;
using archive_fields::Field;
struct Native {
    Counts counts;
    Flags flags;
    static void Register() {
        STRATEGY_RegisterMaps();
        STRATEGY_RegisterMaps();
        SER_RunHelpers();
        bptest::Describe<Counts>();
        bptest::Describe<Flags>();
    }
    static void Finish() {}
    void Seed(U i) {
        auto file=std::shared_ptr<FILE>(std::tmpfile(),std::fclose);
        Require(bool(file));
        Sample{i}.Fill(file.get());
        BinaryReadArchive a(file);
        RTYPE_Of<Counts>()->mSerLoad(&a,&counts,1,nullptr);
        RTYPE_Of<Flags>()->mSerLoad(&a,&flags,1,nullptr);
    }
    void Check(U i) {
        Require(counts==Sample{i}.Seed<Counts>(nullptr,false));
        Require(flags==Sample{i}.Seed<Flags>(nullptr,true));
        bptest::Lexical(RTYPE_Of<Counts>(),&counts);
        bptest::Lexical(RTYPE_Of<Flags>(),&flags);
    }
    void Write(FILE* file,U i) {
        Seed(i);
        Check(i);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Field(a,counts);
        Field(a,flags);
    }
    void Read(FILE* file,U i) {
        Seed(i+5);
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Field(a,counts);
        Field(a,flags);
        Check(i);
        U n=U(counts.size());
        for (U step=0;step<n && step<i%14;++step) {
            auto it=std::next(counts.begin(),(i+step*5)%U(counts.size()));
            auto next=std::next(it);
            Require(counts.erase(it)==next);
        }
        bptest::Lexical(RTYPE_Of<Counts>(),&counts);
        n=U(flags.size());
        for (U step=0;step<n && step<i%12;++step) {
            auto it=std::next(flags.begin(),(i+step*7)%U(flags.size()));
            auto next=std::next(it);
            Require(flags.erase(it)==next);
        }
        bptest::Lexical(RTYPE_Of<Flags>(),&flags);
    }
};
} // namespace strategymaps
int main(int argc,char** argv) {
    try { return simarmy::Cases<strategymaps::Native>(argc>1 ? std::atoi(argv[1]):512,"strategymaps64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"strategymaps %s\n",e.what()); return 2; }
}
