#include "blueprint_types.h"
#include "conditionitem_native.h"
#include "conditiontask_fixture.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/SimEconomy.h"

namespace conditiontask {
using namespace conditionitem;
using Task=AiSkirmishConditions;
struct Native {
    Catalog catalog;
    static void CheckType(Task& task) {
        auto ref=task.GetDerivedObjectRef();
        Require(ref.mObj==&task && ref.mType==RTYPE_Of<Task>());
        Require(REF_UpcastStatic(REF_MakeDynamic(static_cast<CTask*>(&task)),task.GetClass()).mObj==&task);
    }
    static void Register() {
        CArmyImpl::RegisterArchive();
        SER_RunHelpers();
        auto* t=bptest::Describe<Task>();
        auto ref=t->NewRef();
        CheckType(*static_cast<Task*>(ref.mObj));
        ref.Delete();
        alignas(Task) unsigned char storage[sizeof(Task)];
        auto place=reinterpret_cast<RRef*(*)(RRef*,void*)>(t->mFuncs[3]);
        place(&ref,storage);
        Require(ref.mObj==storage && ref.mType==t);
        CheckType(*static_cast<Task*>(ref.mObj));
        reinterpret_cast<void(*)(void*)>(t->mFuncs[5])(storage);
    }
    static void Finish() {
        Require(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CAiBrain::InstanceCount());
    }
    void Setup(CArmyImpl& army,const Sample& d,bool read) {
        if (read && d.Mode()<2) return;
        army.mBrain=std::make_unique<CAiBrain>();
        auto& b=*army.GetBrain();
        b.mArmy=&army;
        if (read && d.Mode()<4) return;
        auto& stage=b.mSkirmish->mStages[4];
        stage=std::make_unique<CTaskStage>();
        b.mTaskStages[4]=stage.get();
        b.StartSkirmishConditions();
        auto& task=*b.GetSkirmishConditions();
        task.mThread->mPending=int(d.Delay());
        if (d.Wait()) task.mThread->StartWaiting();
        auto add=[&](Entry e) {
            auto item=std::make_unique<AiConditionItem>();
            catalog.Fill(*item,e);
            task.mEntries.push_back(std::move(item));
        };
        if (read) {
            task.mBrain=nullptr;
            if (d.Prefix()) add(d.Rule(1));
            return;
        }
        if (d.Mode()<2) b.StartPositionQuery();
        for (U n=0;n<d.Count();++n) {
            add(d.Rule(n));
            task.mCached.push_back(d.Count()-1-n);
            task.mQueries.push_back(n);
        }
        if (d.HasNull()) task.mEntries.push_back(nullptr);
        task.mPeriod=d.Period();
        task.mNextCached=d.First();
        task.mNextQuery=d.Query();
    }
    template<class Archive> void Transfer(Archive& a,CArmyImpl& army,const Sample& d) {
        constexpr bool read=std::is_same_v<Archive,BinaryReadArchive>;
        catalog.Bind(a);
        auto bind=[&](auto* p) {
            if constexpr (read) a.PreRegister(REF_MakeDynamic(p));
            else a.PreRegisterOwned(REF_MakeDynamic(p));
        };
        bind(&army);
        if (d.Mode()>=2) bind(army.GetBrain());
        if (!d.Mode()) Field(a,army);
        else if (d.Mode()==1) TransferOwned(a,army.mBrain);
        else if (d.Mode()<4) {
            auto& b=*army.GetBrain();
            auto& state=*b.mSkirmish;
            if (d.Mode()==3) TransferOwned(a,state.mStages[4]);
            TransferOwned(a,state.mConditions);
            if (d.Mode()==2) TransferOwned(a,state.mStages[4]);
            b.mTaskStages[4]=state.mStages[4].get();
        } else {
            auto* task=army.GetBrain()->GetSkirmishConditions();
            if constexpr (read) task->GetClass()->mSerLoad(&a,task,1,nullptr);
            else task->GetClass()->mSerSave(&a,task,1,nullptr);
        }
        auto& cached=army.GetBrain()->GetSkirmishConditions()->mCached;
        std::vector<int> ids;
        if constexpr (!read) ids.assign(cached.begin(),cached.end());
        Field(a,ids);
        Require(ids==std::vector<int>(cached.begin(),cached.end()));
    }
    void Write(FILE* file,U i) {
        Sample d{i};
        CArmyImpl army;
        Setup(army,d,false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
        Transfer(a,army,d);
        Require(!a.mResets);
    }
    void Read(FILE* file,U i) {
        Sample d{i};
        CArmyImpl army;
        Setup(army,d,true);
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},file));
            Transfer(a,army,d);
        }
        auto& b=*army.GetBrain();
        auto& task=*b.GetSkirmishConditions();
        auto* stage=b.mTaskStages[4];
        auto* thread=task.mThread;
        Require(b.mArmy==&army && task.mBrain==&b && thread && !task.mOwned);
        Require(thread->mStage==stage && thread->mTaskTop==&task && thread->mPending==int(d.Delay()));
        Require(thread->mWaiting==d.Wait() && (d.Wait()?stage->mWaiting:stage->mRunning).mNext==thread);
        if (d.Mode()<2) Require(b.mSkirmish->mPositionQuery && b.mSkirmish->mPositionQuery->mBrain==&b);
        CheckType(task);
        Require(task.mPeriod==d.Period() && task.mNextCached==d.First() && task.mNextQuery==d.Query());
        Require(task.mEntries.size()==d.Count()+d.Prefix()+d.HasNull());
        if (d.Prefix()) catalog.Check(*task.mEntries.front(),d.Rule(1));
        for (U n=0;n<d.Count();++n) {
            catalog.Check(*task.mEntries[n+d.Prefix()],d.Rule(n));
            Require(task.mCached[n]==d.Count()-1-n && task.mQueries[n]==n);
        }
        if (d.HasNull()) Require(!task.mEntries.back());
        army.mEconomy=std::make_unique<CEconomy>();
        auto& e=army.mEconomy->mTotals.mValues[0];
        if (d.Wait()) thread->StopWaiting();
        for (U k=0;k<8;++k) {
            e.mEnergy=d.Energy()+float(k)/8;
            e.mMass=d.Mass()-float(k)/8;
            stage->Tick();
            task.QueryNext();
            std::printf(" %u,%u:",task.mNextCached,task.mNextQuery);
            for (U j=0;j<d.Count();++j) std::printf("%u",U(task.mEntries[j]->mResult));
        }
    }
};
} // namespace conditiontask
int main(int argc,char** argv) {
    try { return simarmy::Cases<conditiontask::Native>(argc>1 ? std::atoi(argv[1]):512,"conditiontask64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"conditiontask %s\n",e.what()); return 2; }
}
