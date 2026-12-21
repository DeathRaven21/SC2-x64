#include "econser_fixture.h"
#include "../src/moho/SimEconomyArchive.h"
#include "../src/moho/UnitEconomy.h"
#include "../src/moho/Sim.h"
#include "../src/moho/ArchiveFields.h"

namespace econser {
using namespace Moho;
using namespace Moho::archive_fields;
using namespace gpg;
struct Native {
    Sim sim;
    Native() {
        ECON_RegisterSimArchive();
        ECON_RegisterSimArchive();
        SER_RunHelpers();
        for (auto* t:{RTYPE_Of<CEconomy>(),RTYPE_Of<CEconStorage>(),RTYPE_Of<CEconRequest>()}) {
            Check(t->mSerLoadConstruct && t->mSerLoad && t->mSerSave);
            std::puts(t->GetName());
        }
    }
    void Save(FILE* file,U i) {
        Data d{i};
        CEconomy e;
        std::unique_ptr<CEconRequest> requests[6];
        e.mSim=d.HasSim()?&sim:nullptr;
        e.mArmyIndex=d.Army();
        e.mSharing=d.Sharing();
        if (d.HasStorage())
            e.mStorage=std::make_unique<CEconStorage>(e,SEconValue{d.Storage(0),d.Storage(1),d.Storage(2)});
        for (U k=0;k<3;++k) {
            e.mGiven[k]=Scalar(i+k);
            e.mRecorded[k]=Scalar(i+k+3);
            e.mTotals.mTotals[k]=d.Total(k);
        }
        for (U k=0;k<15;++k) e.mTotals.mValues[k/3][k%3]=Scalar(i+6+k);
        for (U j=0;j<d.Count();++j) {
            requests[j]=std::make_unique<CEconRequest>(e,SEconValue{});
            for (U k=0;k<3;++k) {
                requests[j]->mRequested[k]=d.Demand(j,k);
                requests[j]->mAvailable[k]=d.Available(j,k);
            }
        }
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegisterOwned(REF_MakeDynamic(&sim));
        auto ref=REF_MakeDynamic(&e);
        RRef owner{};
        if (d.Direct()) {
            a.PreRegisterOwned(ref);
            ref.mType->mSerSave(&a,&e,0,&owner);
        } else a.WritePointer(ref,kTrackOwned,&owner);
        if (e.mStorage) RTYPE_Of<CEconStorage>()->mSerSave(&a,e.mStorage.get(),0,&owner);
        for (U j=d.Count();j>0;--j) {
            TransferOwned(a,requests[j-1]);
            RTYPE_Of<CEconRequest>()->mSerSave(&a,requests[j-1].get(),0,&owner);
        }
        for (int n=0;n<3;++n) {
            TransferUnowned(a,requests[0].get());
            TransferUnowned(a,&e);
        }
    }
    void Load(FILE* file,U i) {
        Data d{i};
        BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        a.PreRegister(REF_MakeDynamic(&sim));
        std::unique_ptr<CEconomy> e;
        std::unique_ptr<CEconRequest> requests[6];
        RRef owner{};
        if (d.Direct()) {
            auto* t=RTYPE_Of<CEconomy>();
            SerConstructResult result;
            t->mSerLoadConstruct(&a,0,&owner,&result);
            Check(result.mObj && result.mType==t && result.mState==kTrackUnowned);
            e.reset(static_cast<CEconomy*>(result.mObj));
            a.PreRegister(REF_MakeDynamic(e.get()));
            t->mSerLoad(&a,e.get(),0,&owner);
        } else TransferOwned(a,e);
        Check(e && e->mSim==(d.HasSim()?&sim:nullptr) && e->mArmyIndex==d.Army() && e->mSharing==d.Sharing());
        for (U k=0;k<3;++k) {
            Check(e->mGiven[k]==Scalar(i+k) && e->mRecorded[k]==Scalar(i+k+3));
            Check(e->mTotals.mTotals[k]==d.Total(k));
        }
        for (U k=0;k<15;++k) Check(e->mTotals.mValues[k/3][k%3]==Scalar(i+6+k));
        Check(bool(e->mStorage)==d.HasStorage());
        if (e->mStorage) {
            for (U k=0;k<3;++k) Check(e->mStorage->Get()[k]==d.Storage(k));
            RTYPE_Of<CEconStorage>()->mSerLoad(&a,e->mStorage.get(),0,&owner);
            for (U k=0;k<3;++k) Check(e->mTotals.mTotals[k]==d.Total(k));
        }
        for (U j=d.Count();j>0;--j) {
            auto& r=requests[j-1];
            TransferOwned(a,r);
            Check(r!=nullptr);
            for (U k=0;k<3;++k) Check(r->mRequested[k]==d.Demand(j-1,k) && r->mAvailable[k]==d.Available(j-1,k));
            RTYPE_Of<CEconRequest>()->mSerLoad(&a,r.get(),0,&owner);
        }
        for (int n=0;n<3;++n) {
            CEconRequest* req=nullptr;
            CEconomy* eco=nullptr;
            TransferUnowned(a,req);
            TransferUnowned(a,eco);
            Check(req==requests[0].get() && eco==e.get());
        }
        for (int n=0;n<2;++n) {
            DListNode extra;
            extra.MoveToTailOf(&e->mRequests);
            Check(e->mRequests.mPrev==&extra);
            extra.Unlink();
            auto* first=e->mRequests.mNext;
            for (U j=0;j<d.Count();++j) {
                Check(first==requests[j].get());
                first=first->mNext;
            }
            Check(first==&e->mRequests);
        }
        auto* node=&e->mRequests;
        for (U j=0;j<d.Count();++j) {
            auto* r=requests[j].get();
            Check(node->mNext==r && r->mPrev==node);
            node=r;
            Check(r->Fraction()==d.Fraction(j));
            auto used=r->Consume({d.Need(j,0),d.Need(j,1),d.Need(j,2)});
            for (U k=0;k<3;++k) d.VerifyUse(j,k,used[k],r->mAvailable[k]);
        }
        Check(node->mNext==&e->mRequests && e->mRequests.mPrev==node);
        if (e->mStorage && (i&8)) {
            e->mStorage.reset();
            for (U k=0;k<3;++k)
                Check(e->mTotals.mTotals[k]==d.Total(k)-int(d.Storage(k)));
        }
        if (i&1) e.reset();
        for (auto& r:requests) r.reset();
        if (e) Check(e->mRequests.Empty());
    }
};
} // namespace econser
int main(int argc,char** argv) {
    return entityser::Run<econser::Native>(argc>1?std::atoi(argv[1]):512);
}
