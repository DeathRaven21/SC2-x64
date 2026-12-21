#include "basebrain_fixture.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/AiSkirmishBaseState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/AiSkirmishTypes.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/Unit.h"

namespace basebrain {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
using Jobs=AiSkirmishBaseState;
using Manager=AiSkirmishManager;
struct Native {
    Sim sim;
    Unit unit;
    static void Register() {
        CArmyImpl::RegisterArchive();
        SER_RunHelpers();
    }
    static void Finish() {
        Require(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CAiBrain::InstanceCount());
    }
    static Manager& Job(Jobs& s,U j) {
        if (!j) return *s.mFactories;
        if (j==1) return *s.mEngineers;
        return *s.mFormations;
    }
    static RType* Role(U n) {
        if (!n) return RTYPE_Of<AiSkirmishFactoryItem>();
        if (n==1) return RTYPE_Of<AiSkirmishEngineerItem>();
        return RTYPE_Of<AiSkirmishFormItem>();
    }
    void Setup(CArmyImpl& army,Case d,bool read) {
        army.mConstant.mIndex=d.Index();
        unit.mSkirmishBase=nullptr;
        unit.mSkirmishItem=nullptr;
        if (read && d.Mode()<2) return;
        auto& b=*(army.mBrain=std::make_unique<CAiBrain>());
        if (read && d.Mode()==2) return;
        b.mArmy=&army;
        b.mSim=&sim;
        auto& state=*b.mSkirmish;
        auto& stage=*(state.mStages[4]=std::make_unique<CTaskStage>());
        b.mTaskStages[4]=&stage;
        b.StartPositionQuery();
        auto& m=*(state.mStrategic=std::make_unique<AiSkirmishStrategicManager>());
        b.mCommandSpending=&m;
        m.mBrain=&b;
        if (d.StrategyFirst()) stage.NewThread(&m,false);
        auto& base=*m.mOwnedBases.emplace_back(std::make_unique<AiSkirmishBase>());
        m.mBases[d.Name()]=&base;
        auto& s=*base.mState;
        s.mBrain=&b;
        s.mBudget=std::make_unique<AiSkirmishResourceManager>();
        base.mResources=s.mBudget.get();
        base.mResources->mSim=&sim;
        s.mName=d.Name();
        s.mActive=true;
        s.mUnitCounts["alpha"]=3;
        for (U n=0;n<3;++n) {
            auto& task=Job(s,n);
            task.Start(b,d.Name());
            if (n<2) task.mUnits.mMembers.resize(1,&unit);
            for (U j=0;j<3;++j) {
                auto ref=REF_UpcastStatic(Role(n)->NewRef(),RTYPE_Of<AiSkirmishItem>());
                auto& item=*task.mOwnedItems.emplace_back(static_cast<AiSkirmishItem*>(ref.mObj));
                item.mBrain=&b;
                item.mPriority=d.Priority(j);
                item.mStarts=int(d.i+n);
                item.mBaseName=d.Name();
                task.mItems.push_back(&item);
            }
            if (d.Wait(n)) task.mThread->StartWaiting();
        }
        if (!read) {
            unit.mSkirmishBase=&base;
            unit.mSkirmishItem=Job(s,d.UnitJob()).mItems.front();
        }
        if (!d.StrategyFirst()) stage.NewThread(&m,false);
        b.StartSkirmishConditions();
        auto& conditions=*b.GetSkirmishConditions();
        conditions.mPeriod=12;
        conditions.mThread->mPending=int(d.Delay());
    }
    template<class A> void Transfer(A& a,CArmyImpl& army,Case d) {
        auto bind=[&](auto* object) {
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(REF_MakeDynamic(object));
            else a.PreRegisterOwned(REF_MakeDynamic(object));
        };
        bind(&sim);
        bind(&army);
        bind(&unit);
        if (d.Mode()>=2) bind(army.GetBrain());
        if (d.BaseFirst()) UNIT_TransferAiLinks(a,unit);
        if (!d.Mode()) Field(a,army);
        else if (d.Mode()==1) TransferOwned(a,army.mBrain);
        else Field(a,*army.GetBrain());
        if (!d.BaseFirst()) UNIT_TransferAiLinks(a,unit);
    }
    void Dispose(AiSkirmishStrategicManager& m) {
        unit.mSkirmishBase=nullptr;
        unit.mSkirmishItem=nullptr;
        m.mBases.clear();
        m.mOwnedBases.clear();
    }
    void Write(FILE* f,U i) {
        CArmyImpl army;
        Setup(army,{i},false);
        {
            BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,army,{i});
            Require(!a.mResets);
        }
        Dispose(*army.GetBrain()->GetStrategicManager());
    }
    void Read(FILE* f,U i) {
        Case d{i};
        CArmyImpl army;
        Setup(army,d,true);
        auto* existing=army.GetBrain();
        {
            BinaryReadArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
            Transfer(a,army,d);
        }
        auto& b=*army.GetBrain();
        auto& m=*b.GetStrategicManager();
        auto& base=*m.mBases.at(d.Name());
        auto& stage=*b.mTaskStages[4];
        auto& s=*base.mState;
        Require(!existing || existing==&b);
        Require(b.mArmy==&army && b.mSim==&sim && &base==unit.mSkirmishBase);
        Require(s.mBrain==&b && s.mBudget.get()==base.mResources && base.mResources->mSim==&sim);
        Require(base.Count("alpha")==3 && Job(s,d.UnitJob()).mItems[0]==unit.mSkirmishItem);
        CTaskThread* threads[3]{};
        for (U n=0;n<3;++n) {
            auto& job=Job(s,n);
            auto* thread=threads[n]=job.mThread;
            Require(thread && thread->mStage==&stage && thread->mTaskTop==&job && !job.mOwned);
            Require(job.mBrain==&b && job.mBaseName==d.Name() && thread->mWaiting==d.Wait(n));
            if (n<2) Require(job.mUnits.mMembers.size()==1 && job.mUnits.mMembers[0]==&unit);
            Require(job.mItems.size()==3 && job.mOwnedItems.size()==3);
            for (U j=0;j<3;++j) {
                auto* item=job.mItems[j];
                Require(REF_MakeDynamic(item).mType==Role(n) && item==job.mOwnedItems[j].get());
                Require(item->mBrain==&b && item->mPriority==d.Priority(j) && item->mStarts==int(d.i+n));
            }
        }
        // The two ticks visit the restored jobs without invoking the
        // strategic manager's once-per-ten-ticks map survey.
        sim.mTick=int(d.Index()+1);
        stage.Tick();
        for (U n=0;n<3;++n) if (d.Wait(n)) Job(s,n).Wake(0,false);
        ++sim.mTick;
        stage.Tick();
        for (U n=0;n<3;++n) {
            auto& job=Job(s,n);
            d.Show(n,job.mNext,U(job.mItems[0]->mPriority),U(threads[n]->mPending));
        }
        Require(unit.mSkirmishItem==Job(s,d.UnitJob()).mItems[2]);
        Dispose(m);
        for (auto* thread:threads) Require(!thread->mTaskTop);
    }
};
} // namespace basebrain

int main(int argc,char** argv) {
    try { return simarmy::Cases<basebrain::Native>(argc>1?std::atoi(argv[1]):512,"basebrain64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"basebrain %s\n",e.what()); return 2; }
}