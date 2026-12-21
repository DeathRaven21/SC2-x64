#include "blueprint_types.h"
#include "positionser_fixture.h"
#include "../src/moho/AiBrainArchive.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/CAiBrain.h"

namespace positionser {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Point=PositionQuery::Point;
using Points=std::vector<Point>;
struct Native {
    static void Register() {
        BRAIN_RegisterArchive();
        SER_RunHelpers();
        bptest::Describe<PositionQuery>();
        bptest::Describe<Points>();
    }
    static void Finish() { Require(!CAiBrain::InstanceCount()); }
    static void CheckType(PositionQuery& q) {
        auto* type=RTYPE_Of<PositionQuery>();
        auto ref=q.GetDerivedObjectRef();
        Require(q.GetClass()==type && ref.mObj==&q && ref.mType==type);
        Require(REF_UpcastStatic(REF_MakeDynamic(&q),type).mObj==&q);
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        auto b=std::make_unique<CAiBrain>();
        auto& q=b->mSkirmish->mPositionQuery;
        q=std::make_unique<PositionQuery>(d.Link()?b.get():nullptr);
        CheckType(*q);
        q->mResult=d.Point<Point>(71);
        Points list;
        auto* indexed=RTYPE_Of<Points>()->IsIndexed();
        indexed->SetCount(&list,17);
        indexed->SetCount(&list,8);
        for (U n=0;n<8;++n) {
            auto ref=indexed->SubscriptIndex(&list,n);
            Require(ref.mObj==&list[n] && ref.mType==RTYPE_Of<Point>());
            list[n]=d.Point<Point>(n+45);
        }
        bptest::Lexical(RTYPE_Of<Points>(),&list);
        for (U n=0;n<d.Count();++n) q->mCandidates.push_back(d.Point<Point>(n));
        q->Within({},1);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        if (d.Mode()) a.PreRegisterOwned(REF_MakeDynamic(b.get()));
        Field(a,list);
        if (!d.Mode()) TransferOwned(a,b);
        else if (d.Mode()==1) TransferOwned(a,q);
        else if (d.Mode()==2) Field(a,*q);
        else {
            auto* t=q->GetClass();
            SerSaveConstructResult out;
            t->mSerSaveConstructArgs(&a,q.get(),1,nullptr,&out);
            Require(out.mState==kTrackUnowned && out.mSaveFields);
            t->mSerSave(&a,q.get(),1,nullptr);
        }
        TransferUnowned(a,q->mBrain);
        Require(!a.mResets);
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        std::unique_ptr<CAiBrain> b;
        CAiBrain* linked=nullptr;
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            if (d.Mode()) {
                b=std::make_unique<CAiBrain>();
                a.PreRegister(REF_MakeDynamic(b.get()));
            }
            Points list;
            Field(a,list);
            Require(RTYPE_Of<Points>()->IsIndexed()->GetCount(&list)==8);
            for (U n=0;n<8;++n) d.Check(list[n],n+45);
            if (!d.Mode()) TransferOwned(a,b);
            else {
                auto& q=b->mSkirmish->mPositionQuery;
                if (d.Mode()==1) TransferOwned(a,q);
                else if (d.Mode()==2) {
                    q=std::make_unique<PositionQuery>(d.Link()?nullptr:b.get());
                    q->Within({},2);
                    Field(a,*q);
                } else {
                    auto* t=RTYPE_Of<PositionQuery>();
                    SerConstructResult out;
                    t->mSerLoadConstruct(&a,1,nullptr,&out);
                    Require(out.mObj && out.mType==t && out.mState==kTrackUnowned);
                    q.reset(static_cast<PositionQuery*>(out.mObj));
                    Require(q->mBrain==(d.Link()?b.get():nullptr));
                    t->mSerLoad(&a,q.get(),1,nullptr);
                }
            }
            TransferUnowned(a,linked);
        }
        Require(b && b->mSkirmish->mPositionQuery);
        auto& q=*b->mSkirmish->mPositionQuery;
        Require(linked==(d.Link()?b.get():nullptr) && q.mBrain==linked);
        CheckType(q);
        d.Check(q.mResult,71);
        Require(q.mCandidates.size()==d.Count());
        for (U n=0;n<d.Count();++n) d.Check(q.mCandidates[n],n);
        Require(q.mFilters.size()==U(d.Filter()));
        d.Print(q.First());
    }
};
} // namespace positionser
int main(int argc,char** argv) {
    try { return simarmy::Cases<positionser::Native>(argc>1 ? std::atoi(argv[1]):512,"positionser64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"positionser %s\n",e.what()); return 2; }
}
