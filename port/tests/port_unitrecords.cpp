#include "unitrecords_fixture.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitLifecycle.h"
#include "../src/moho/ArchiveFields.h"

namespace unitrecords {
using namespace Moho;
using namespace gpg;
struct Native {
    Unit actor,other;
    IFormationInstance formation;

    Native() {
        UNIT_RegisterRecords();
        UNIT_RegisterRecords();
        SER_RunHelpers();
        auto* cache=RTYPE_Of<SInfoCache>();
        auto* damage=RTYPE_Of<TrackedDamage>();
        Check(cache && cache->mSize==sizeof(SInfoCache) && cache->mSerLoad && cache->mSerSave);
        Check(damage && damage->mSize==sizeof(TrackedDamage) && damage->mSerLoadConstruct);
        std::puts(cache->GetName());
        std::puts(damage->GetName());
    }
    Unit* UnitFor(U link) { return link==1 ? &actor:link==2 ? &other:nullptr; }
    void Clear() {
        actor.mUnit890.Set(nullptr);
        actor.mTrackedDamage.clear();
        actor.mLifecycle.reset();
        actor.mGuardState->goalMargin=0;
        Check(!static_cast<IUnit&>(actor).mWeakHead && !static_cast<IUnit&>(other).mWeakHead);
    }
    void Save(FILE* file,U i) {
        Data d{i};
        auto& c=actor.EnsureLifecycle().mInfoCache;
        c.mFormation=d.Formation() ? &formation:nullptr;
        actor.mUnit890.Set(UnitFor(d.Link()));
        c.mUnknown898=d.Word();
        c.mUnknown89C=d.Flag();
        actor.mGuardState->goalMargin=Scalar(i);
        c.mUnknown8A4=Scalar(i+1);
        c.mUnknown8A8={Scalar(i+2),Scalar(i+3),Scalar(i+4)};
        for (U j=0;j<d.Count();++j) {
            auto link=d.Source(j);
            actor.mTrackedDamage.push_back(link==3 ? nullptr:
                std::make_unique<TrackedDamage>(UnitFor(link),d.Amount(j),int(d.Tick(j))));
        }
        {
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            a.PreRegisterOwned(REF_MakeDynamic(&actor));
            a.PreRegisterOwned(REF_MakeDynamic(&other));
            a.PreRegisterOwned(REF_MakeDynamic(&formation));
            UNIT_TransferCache(a,actor);
            archive_fields::TransferUnowned(a,c.mFormation);
            UNIT_TransferTrackedDamage(a,actor);
            std::unique_ptr<TrackedDamage> owned;
            if (i%3) owned=std::make_unique<TrackedDamage>(&other,Scalar(i+1),int(i*7919));
            archive_fields::TransferOwned(a,owned);
            if (i%5==0) {
                TrackedDamage extra(&other,Scalar(i),int(i));
                RRef owner{};
                RTYPE_Of<TrackedDamage>()->mSerSave(&a,&extra,0,&owner);
            }
        }
        Clear();
    }
    void Load(FILE* file,U i) {
        Data d{i};
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(REF_MakeDynamic(&actor));
        a.PreRegister(REF_MakeDynamic(&other));
        a.PreRegister(REF_MakeDynamic(&formation));
        if (i%3==0) actor.mTrackedDamage.resize(20);
        UNIT_TransferCache(a,actor);
        IFormationInstance* borrowed=nullptr;
        archive_fields::TransferUnowned(a,borrowed);
        UNIT_TransferTrackedDamage(a,actor);
        std::unique_ptr<TrackedDamage> owned;
        archive_fields::TransferOwned(a,owned);
        Check(bool(owned)==bool(i%3));
        if (owned) {
            Check(owned->mSource.Get()==&other && owned->mAmount==Scalar(i+1) && U(owned->mTick)==i*7919);
            owned.reset();
        }
        if (i%5==0) {
            TrackedDamage extra(nullptr,0,0);
            RRef owner{};
            RTYPE_Of<TrackedDamage>()->mSerLoad(&a,&extra,0,&owner);
            Check(extra.mSource.Get()==&other && extra.mAmount==Scalar(i) && extra.mTick==int(i));
        }
        const auto& c=actor.mLifecycle->mInfoCache;
        Check(c.mFormation==borrowed && borrowed==(d.Formation()?&formation:nullptr));
        Check(actor.mUnit890.Get()==UnitFor(d.Link()));
        Check(c.mUnknown898==d.Word() && c.mUnknown89C==d.Flag());
        Check(actor.mGuardState->goalMargin==Scalar(i) && c.mUnknown8A4==Scalar(i+1));
        Check(c.mUnknown8A8.x==Scalar(i+2) && c.mUnknown8A8.y==Scalar(i+3) && c.mUnknown8A8.z==Scalar(i+4));
        Check(actor.mTrackedDamage.size()==d.Count());
        for (U j=0;j<d.Count();++j) {
            auto* p=actor.mTrackedDamage[j].get();
            auto link=d.Source(j);
            Check((p==nullptr)==(link==3));
            if (p) Check(p->mSource.Get()==UnitFor(link) && p->mAmount==d.Amount(j) && U(p->mTick)==d.Tick(j));
        }
        Clear();
    }
};
} // namespace unitrecords
int main(int argc,char** argv) {
    return entityser::Run<unitrecords::Native>(argc>1?std::atoi(argv[1]):1024);
}
