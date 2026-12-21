#include "strategybrain_fixture.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/AiSkirmishStrategicManager.h"
#include "../src/moho/ArchiveFields.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/CAiBrain.h"
#include "../src/moho/Sim.h"
#include "../src/moho/SimEconomy.h"

namespace strategybrain {
using namespace Moho;
using namespace gpg;
using namespace archive_fields;
struct Native {
    Sim sim;
    static void Register() {
        CArmyImpl::RegisterArchive();
        SER_RunHelpers();
    }
    static void Finish() {
        Require(!TaskInstanceCount() && !TaskThreadInstanceCount() && !CAiBrain::InstanceCount());
    }
    void Setup(CArmyImpl& army,Case d,bool read) {
        army.mConstant.mIndex=d.Index();
        if (read && d.Mode()<2) return;
        auto& b=*(army.mBrain=std::make_unique<CAiBrain>());
        if (read && d.Mode()==2) return;
        b.mArmy=&army;
        b.mSim=&sim;
        auto& state=*b.mSkirmish;
        auto& stage=*(state.mStages[4]=std::make_unique<CTaskStage>());
        b.mTaskStages[4]=&stage;
        b.StartPositionQuery();
        auto conditions=[&] {
            b.StartSkirmishConditions();
            auto* t=b.GetSkirmishConditions();
            t->mPeriod=d.Period();
            t->mThread->mPending=int(d.Delay());
        };
        if (d.ConditionsFirst()) conditions();
        if (d.Present() || read) {
            auto& m=*(state.mStrategic=std::make_unique<AiSkirmishStrategicManager>());
            b.mCommandSpending=&m;
            m.mBrain=&b;
            stage.NewThread(&m,false);
            m.mResources=std::make_unique<AiSkirmishResourceManager>();
            m.mResources->mSim=&sim;
            m.mTeamOwner=std::make_shared<AiSkirmishTeamManager>();
            m.mTeam=m.mTeamOwner.get();
            m.mTeam->mLeader=d.Index()+!d.Leader();
            m.mTeam->mTarget=d.i;
            m.mTargetTicks=int(d.Targets());
            m.mLeaderTicks=int(d.Leaders());
            m.mThreatTicks=int(d.Threat());
            if (d.Events() || read) {
                auto& e=*(m.mEvents=std::make_unique<AiSkirmishEventManager>());
                e.mBrain=&b;
                e.mPeriod=d.Period()+2;
                auto* thread=stage.NewThread(&e,false);
                thread->mPending=int(d.Delay());
                if (d.Wait()) thread->StartWaiting();
            }
        }
        if (!d.ConditionsFirst()) conditions();
    }
    template<class A> void Transfer(A& a,CArmyImpl& army,Case d) {
        auto bind=[&](auto* object) {
            if constexpr (std::is_same_v<A,BinaryReadArchive>) a.PreRegister(REF_MakeDynamic(object));
            else a.PreRegisterOwned(REF_MakeDynamic(object));
        };
        bind(&sim);
        bind(&army);
        if (d.Mode()>=2) bind(army.GetBrain());
        if (!d.Mode()) Field(a,army);
        else if (d.Mode()==1) TransferOwned(a,army.mBrain);
        else Field(a,*army.GetBrain());
    }
    void Write(FILE* f,U i) {
        CArmyImpl army;
        Setup(army,{i},false);
        BinaryWriteArchive a(std::shared_ptr<FILE>(std::shared_ptr<FILE>{},f));
        Transfer(a,army,{i});
        Require(!a.mResets);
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
        auto& state=*b.mSkirmish;
        auto& stage=*b.mTaskStages[4];
        auto& t=*b.GetSkirmishConditions();
        Require(!existing || existing==&b);
        Require(b.mArmy==&army && b.mSim==&sim && state.mStages[4].get()==&stage);
        Require(state.mPositionQuery && state.mPositionQuery->mBrain==&b);
        auto check=[&](CTask& task,U delay,bool waiting) {
            auto* thread=task.mThread;
            Require(thread && thread->mStage==&stage && thread->mTaskTop==&task && !task.mOwned);
            Require(thread->mPending==int(delay) && thread->mWaiting==waiting);
        };
        check(t,d.Delay(),false);
        Require(t.mBrain==&b && t.mPeriod==d.Period());
        auto* p=b.GetStrategicManager();
        Require(p==state.mStrategic.get() && bool(p)==d.Present() && b.mCommandSpending==p);
        if (!p) return;
        auto& m=*p;
        check(m,0,false);
        Require(m.mBrain==&b && m.mResources && m.mResources->mSim==&sim);
        Require(m.mTeam && m.mTeam==m.mTeamOwner.get() && m.mTeam->mTarget==i);
        Require(bool(m.mEvents)==d.Events());
        if (auto* e=m.mEvents.get()) {
            check(*e,d.Delay(),d.Wait());
            Require(e->mBrain==&b && e->mPeriod==d.Period()+2);
        }
        sim.mTick=int(d.Tick()+1);
        stage.Tick();
        Require(m.mThreatTicks==int(d.Threat()));
        sim.mTick=int(d.Tick());
        stage.Tick();
        d.Check(m.mTargetTicks,m.mLeaderTicks,m.mThreatTicks,t.mThread->mPending,
                m.mEvents?m.mEvents->mThread->mPending:0);
    }
};
} // namespace strategybrain
int main(int argc,char** argv) {
    try { return simarmy::Cases<strategybrain::Native>(argc>1?std::atoi(argv[1]):512,"strategybrain64.tmp"); }
    catch (const std::exception& e) { std::fprintf(stderr,"strategybrain %s\n",e.what()); return 2; }
}
