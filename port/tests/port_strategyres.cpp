#include "strategyres_fixture.h"
#include "blueprint_types.h"
#include "../src/moho/AiResourceArchive.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/Unit.h"
#include "../src/moho/Sim.h"

namespace strategyres {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Manager=AiSkirmishResourceManager;
struct Native {
    Sim sim;
    Unit actors[4];
    static void Register() {
        STRATEGY_RegisterResources();
        STRATEGY_RegisterResources();
        SER_RunHelpers();
        auto* t=bptest::Describe<Manager>();
        Require(t->mSerLoadConstruct && t->mSerSaveConstructArgs);
    }
    static void Finish() {}
    void Fill(Manager& m,Plan d) {
        m.mSim=d.HasSim()?&sim:nullptr;
        for (U k=0;k<d.Count();++k) {
            auto s=d.Budget(k);
            m.AddResource(EEconResource(k));
            auto& b=*m.mBudgets.at(EEconResource(k));
            b.mType=EEconResource(s.Resource());
            b.mDemand=s.Value(40);
            b.mProduction=s.Value(41);
            b.mStored[ESKIRMISHRES_Slush]=s.Value(42);
        }
        for (U j=0;j<d.Reservations();++j) {
            auto s=d.Entry(j);
            m.mReservations[d.Id(j)]={ESkirmishResourceType(s.Reservation()),
                                      s.Value(0),s.Value(1),s.Value(2),s.Value(3)};
        }
        U k=0;
        for (auto* set:{&m.mFactories,&m.mProducers}) {
            set->mMembers.resize(k?d.Producers():d.Factories(),nullptr);
            for (U j=0;j<set->mMembers.size();++j) set->mMembers[j]=actors+d.Actor(k,j);
            ++k;
        }
    }
    void Check(Manager& m,Plan d,bool existing) {
        Require(m.mSim==(d.HasSim()?&sim:nullptr) && m.mBudgets.size()==d.Count()+U(existing));
        for (U k=0;k<d.Count();++k) {
            auto s=d.Budget(k);
            auto& b=*m.mBudgets.at(EEconResource(k));
            Require(U(b.mType)==s.Resource() && Bits(b.mDemand)==Bits(s.Value(40)) &&
                    Bits(b.mProduction)==Bits(s.Value(41)) && b.mStored.size()==1 &&
                    Bits(m.Stored(ESKIRMISHRES_Slush,EEconResource(k)))==Bits(s.Value(42)));
        }
        if (existing) Require(m.mBudgets.at(EEconResource(7))->mDemand==9.f);
        Require(m.mReservations.size()==d.Reservations()+unsigned(existing));
        for (U j=0;j<d.Reservations();++j) {
            auto s=d.Entry(j);
            auto& r=m.mReservations.at(d.Id(j));
            Require(U(r.mType)==s.Reservation() && Bits(r.mMassSlush)==Bits(s.Value(0)) &&
                    Bits(r.mMass)==Bits(s.Value(1)) && Bits(r.mEnergySlush)==Bits(s.Value(2)) &&
                    Bits(r.mEnergy)==Bits(s.Value(3)));
        }
        if (existing) Require(m.mReservations.at(5).mMass==123.f);
        U k=0;
        for (auto* set:{&m.mFactories,&m.mProducers}) {
            Require(set->mMembers.size()==(k?d.Producers():d.Factories()));
            for (U j=0;j<set->mMembers.size();++j)
                Require(set->mMembers[j]==static_cast<Entity*>(actors+d.Actor(k,j)));
            ++k;
        }
    }
    void Write(FILE* f,U i) {
        Manager first;
        auto second=std::make_unique<Manager>();
        Fill(first,{i}); Fill(*second,{i+7});
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        for (auto& u:actors) a.PreRegisterOwned(REF_MakeDynamic(&u));
        auto* alias=second->mBudgets.empty()?nullptr:second->mBudgets.begin()->second.get();
        TransferUnowned(a,alias);
        if (i%3==0) Field(a,first);
        else RTYPE_Of<Manager>()->mSerSave(&a,&first,1,nullptr);
        TransferOwned(a,second);
        TransferUnowned(a,static_cast<EntitySetBase*>(&second->mProducers));
    }
    void Read(FILE* f,U i) {
        Manager first;
        first.AddResource(EEconResource(7));
        first.mBudgets.at(EEconResource(7))->mDemand=9.f;
        first.mReservations[5].mMass=123.f;
        if (Plan{i}.Reservations()) first.mReservations[0].mMass=-123.f;
        std::unique_ptr<Manager> second;
        AiResourceTypeManager* alias=nullptr;
        EntitySetBase* producers=nullptr;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            a.PreRegister(REF_MakeDynamic(&sim));
            for (auto& u:actors) a.PreRegister(REF_MakeDynamic(&u));
            TransferUnowned(a,alias);
            if (i%3==0) Field(a,first);
            else RTYPE_Of<Manager>()->mSerLoad(&a,&first,1,nullptr);
            TransferOwned(a,second);
            TransferUnowned(a,producers);
        }
        Require(second && producers==&second->mProducers);
        Require(alias==(second->mBudgets.empty()?nullptr:second->mBudgets.begin()->second.get()));
        Check(first,{i},true);
        Check(*second,{i+7},false);
    }
};
} // namespace strategyres
int main(int argc,char** argv) {
    try { return simarmy::Cases<strategyres::Native>(argc>1 ? std::atoi(argv[1]):512,"strategyres64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"strategyres %s\n",e.what()); return 2; }
}
