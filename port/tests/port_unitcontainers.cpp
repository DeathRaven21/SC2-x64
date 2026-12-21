#include "unitcontainers_fixture.h"
#include "pointer_slot.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/UnitContainers.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitLifecycle.h"

namespace unitcontainers {
using namespace Moho;
using namespace gpg;
using Weak=managed_fastvector<ScopedWeakPtr<Entity>>;
using Borrowed=std::vector<TrackedDamage*>;
struct Native {
    Unit actor;
    Entity entities[4];
    TrackedDamage records[4]{{nullptr,1,1},{nullptr,2,2},{nullptr,3,3},{nullptr,4,4}};
    RType *weak,*list,*armor,*ptr;
    FILE* seed=std::tmpfile();
    Native() {
        UNIT_RegisterContainers();
        UNIT_RegisterContainers();
        SER_RunHelpers();
        weak=bptest::Describe<Weak>();
        armor=bptest::Describe<Armor>();
        list=bptest::Describe<Borrowed>();
        ptr=bptest::Describe<TrackedDamage*>();
        Check(seed!=nullptr);
        bptest::TestPointerSlot(ptr,records);
        Borrowed b;
        b.reserve(3);
        auto it=b.insert(b.begin(),records);
        Check(*it==records);
        b.reserve(16);
        Check(b.capacity()>=16 && b.front()==records);
        try { b.reserve(b.max_size()+1);std::abort(); }
        catch (const std::length_error&) {}
    }
    ~Native() { std::fclose(seed); }
    void Copies(const Data& d,const Borrowed& source) {
        Borrowed copy(source),other;
        U n=d.Damage(),pos=d.i%(n+1),runs=1+d.i%9;
        Check(copy==source);
        if (d.i%3!=0) copy.reserve(n+runs+1);
        TrackedDamage* fallback=records;
        const auto& from=n?copy[(d.i/5)%n]:fallback;
        auto* value=from;
        copy.insert(copy.begin()+pos,runs,from);
        Check(copy.size()==n+runs);
        for (U j=0;j<n+runs;++j)
            Check(copy[j]==(j<pos?source[j]:j<pos+runs?value:source[j-runs]));
        if (d.i&1) other.reserve(n+runs+2);
        for (const auto* p:std::initializer_list<const Borrowed*>{&source,&copy,&copy,&source}) {
            other=*p;
            Check(other==*p);
        }
        copy.clear();
        other=copy;
        Check(other.empty());
        auto& fast=actor.mLifecycle->mReconBlips;
        auto* start=fast.begin();
        fast.resize(n,nullptr);
        fast.ResetStorage();
        Check(fast.begin()==start && fast.empty() && fast.capacity()==2);
    }
    void CheckData(const Data& d,Weak& v,Borrowed& b,Armor& m) {
        Check(m==d.Seed(nullptr));
        Check(weak->IsIndexed()->GetCount(&v)==int(d.Weak()) && list->IsIndexed()->GetCount(&b)==int(d.Damage()));
        for (U j=0;j<d.Weak();++j) {
            auto ref=weak->IsIndexed()->SubscriptIndex(&v,j);
            Check(ref.mType==RTYPE_Of<WeakPtr<Entity>>() && ref.mObj==&v[j]);
            Check(v[j].Get()==(d.Index(j)==4?nullptr:entities+d.Index(j)));
        }
        for (U j=0;j<d.Damage();++j) {
            auto ref=list->IsIndexed()->SubscriptIndex(&b,j);
            Check(ref.mType==ptr && ref.mObj==&b[j]);
            Check(b[j]==(d.Index(j)==4?nullptr:records+d.Index(j)));
        }
        bptest::Lexical(weak,&v); bptest::Lexical(armor,&m); bptest::Lexical(list,&b);
    }
    static auto File(FILE* f) { return std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f); }
    void Save(FILE* f,U i) {
        Data d{i};
        Weak& v=actor.mGuardState->targets;
        auto& m=actor.EnsureLifecycle().mArmor;
        Borrowed b;
        d.Seed(seed);
        {
            BinaryReadArchive input(File(seed));
            armor->mSerLoad(&input,&m,1,nullptr);
        }
        weak->IsIndexed()->SetCount(&v,d.Weak());
        list->IsIndexed()->SetCount(&b,d.Damage());
        for (U j=0;j<d.Weak();++j) v[j].Set(d.Index(j)==4?nullptr:entities+d.Index(j));
        for (U j=0;j<d.Damage();++j) b[j]=d.Index(j)==4?nullptr:records+d.Index(j);
        CheckData(d,v,b,m);
        Copies(d,b);
        BinaryWriteArchive a(File(f));
        for (auto& e:entities) a.PreRegisterOwned(REF_MakeDynamic(&e));
        for (auto& t:records) a.PreRegisterOwned(REF_MakeDynamic(&t));
        a.Write(weak,&v,nullptr);
        a.Write(armor,&m,nullptr);
        a.Write(list,&b,nullptr);
        archive_fields::TransferUnowned(a,d.Index(0)==4?nullptr:records+d.Index(0));
        weak->IsIndexed()->SetCount(&v,0);
        for (auto& e:entities) Check(!e.mWeakHead);
    }
    void Load(FILE* f,U i) {
        Data d{i};
        Weak& v=actor.mGuardState->targets;
        auto& m=actor.mLifecycle->mArmor;
        m["discard"]=42;
        Borrowed b(7);
        BinaryReadArchive a(File(f));
        for (auto& e:entities) a.PreRegister(REF_MakeDynamic(&e));
        for (auto& t:records) a.PreRegister(REF_MakeDynamic(&t));
        a.Read(weak,&v,nullptr);
        a.Read(armor,&m,nullptr);
        a.Read(list,&b,nullptr);
        TrackedDamage* borrowed=nullptr;
        archive_fields::TransferUnowned(a,borrowed);
        Check(borrowed==(d.Index(0)==4?nullptr:records+d.Index(0)));
        CheckData(d,v,b,m);
        list->IsIndexed()->SetCount(&b,0);
        actor.mGuardState->targets.ResetStorage();
        for (auto& e:entities) Check(!e.mWeakHead);
    }
};
} // namespace unitcontainers
int main(int argc,char** argv) {
    return entityser::Run<unitcontainers::Native>(argc>1?std::atoi(argv[1]):512);
}
