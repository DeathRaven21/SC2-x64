#include "strategybudget_fixture.h"
#include "pointer_slot.h"
#include "../src/moho/AiBudgetArchive.h"
#include "../src/moho/ArchiveFields.h"

namespace strategybudget {
using namespace gpg;
using namespace Moho;
using namespace archive_fields;
using Budget=AiResourceTypeManager;
using Reservation=AiResourceReservation;
struct Native {
    static void Register() {
        STRATEGY_RegisterBudgets();
        STRATEGY_RegisterBudgets();
        SER_RunHelpers();
        auto* type=bptest::Describe<Budget>();
        auto* reservation=bptest::Describe<Reservation>();
        Require(type->mSerLoadConstruct && type->mFuncs[2] && type->mSerLoad && type->mSerSave);
        Require(reservation->mSerLoad && reservation->mSerSave);
        Budget records[3];
        auto ref=REF_MakeDynamic(&records[1]);
        Require(ref.mObj==records+1 && ref.mType==type);
        bptest::TestPointerSlot(bptest::Describe<Budget*>(),records);
        bptest::Describe<AiResourceValues>();
        bptest::Describe<AiResourceLinks>();
        auto r=RTYPE_Of<Reservation>()->NewRef();
        Require(r.mObj && r.mType==RTYPE_Of<Reservation>());
        r.Delete();
    }
    static void Finish() {}
    static void Fill(Budget& b,Sample d) {
        b.mType=EEconResource(d.Resource());
        U n=0;
        for (auto* values:{&b.mStored,&b.mPercent,&b.mCaps}) {
            for (U k=0;k<d.Length(n);++k)
                values->emplace(ESkirmishResourceType((d.i+7*k)%10),d.Value(n*11+k));
            ++n;
        }
        b.mDemand=d.Value(40);
        b.mProduction=d.Value(41);
    }
    static void CheckMap(AiResourceValues& v,Sample d,U n) {
        auto m=d.Map(n);
        Require(v.size()==m.size());
        for (auto& e:v) Require(Bits(e.second)==m.at(int(e.first)));
        bptest::Lexical(RTYPE_Of<AiResourceValues>(),&v);
    }
    static void Check(Budget& b,Sample d) {
        Require(U(b.mType)==d.Resource() && Bits(b.mDemand)==Bits(d.Value(40)) &&
                Bits(b.mProduction)==Bits(d.Value(41)));
        U n=0;
        for (auto* values:{&b.mStored,&b.mPercent,&b.mCaps}) CheckMap(*values,d,n++);
    }
    void Write(FILE* f,U i) {
        Sample d{i};
        Budget first;
        auto second=std::make_unique<Budget>();
        Fill(first,d);
        Fill(*second,{i+27});
        Budget* targets[]{nullptr,&first,second.get()};
        AiResourceLinks links;
        for (U j=0;j<d.Links();++j) links.emplace(EEconResource(j),targets[d.Pick(j)]);
        Reservation r{ESkirmishResourceType(d.Reservation()),d.Value(42),d.Value(43),d.Value(44),d.Value(45)};
        auto kind=REF_MakeDynamic(&r.mType);
        Require(kind.mObj==&r.mType && kind.mType==RTYPE_Of<ESkirmishResourceType>());
        auto entry=REF_MakeDynamic(&r);
        Require(entry.mObj==&r && entry.mType==RTYPE_Of<Reservation>());
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&first));
        if (i%3==0) Field(a,first);
        else RTYPE_Of<Budget>()->mSerSave(&a,&first,1,nullptr);
        if (i&1) Field(a,links);
        TransferOwned(a,second);
        if (!(i&1)) Field(a,links);
        TransferUnowned(a,targets[d.Pick(0)]);
        Field(a,first.mPercent);
        Field(a,r);
        RTYPE_Of<Reservation>()->mSerSave(&a,&r,1,nullptr);
    }
    void Read(FILE* f,U i) {
        Sample d{i};
        Budget first;
        Fill(first,{i+4});
        std::unique_ptr<Budget> second;
        AiResourceLinks links{{ECON_MASS,&first}};
        Reservation r{},copy{};
        Budget* alias=nullptr;
        AiResourceValues v{{ESKIRMISHRES_All,-99.f}};
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&first));
            if (i%3==0) Field(a,first);
            else RTYPE_Of<Budget>()->mSerLoad(&a,&first,1,nullptr);
            if (i&1) Field(a,links);
            TransferOwned(a,second);
            if (!(i&1)) Field(a,links);
            TransferUnowned(a,alias);
            Field(a,v);
            Field(a,r);
            RTYPE_Of<Reservation>()->mSerLoad(&a,&copy,1,nullptr);
        }
        Require(second && second.get()!=&first);
        Check(first,d);
        Check(*second,{i+27});
        Budget* targets[]{nullptr,&first,second.get()};
        Require(alias==targets[d.Pick(0)] && links.size()==d.Links());
        for (U j=0;j<d.Links();++j) Require(links.at(EEconResource(j))==targets[d.Pick(j)]);
        bptest::Lexical(RTYPE_Of<AiResourceLinks>(),&links);
        CheckMap(v,d,1);
        for (auto* p:{&r,&copy}) Require(U(p->mType)==d.Reservation() &&
            Bits(p->mMassSlush)==Bits(d.Value(42)) && Bits(p->mMass)==Bits(d.Value(43)) &&
            Bits(p->mEnergySlush)==Bits(d.Value(44)) && Bits(p->mEnergy)==Bits(d.Value(45)));
    }
};
} // namespace strategybudget
int main(int argc,char** argv) {
    try { return simarmy::Cases<strategybudget::Native>(argc>1 ? std::atoi(argv[1]):512,"strategybudget64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"strategybudget %s\n",e.what()); return 2; }
}
