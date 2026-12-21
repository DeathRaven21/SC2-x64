#pragma once
#include "brainser_fixture.h"
#include "brainlists_native.h"
#include "brainperson_native.h"
#include "neuralser_native.h"
#include "../src/moho/AiBrainArchive.h"
#include "../src/moho/AiBrainSkirmishState.h"
#include "../src/moho/ArmyImpl.h"
#include "../src/moho/CAiBrain.h"

namespace brainser {
using namespace Moho;
using namespace gpg;

struct References {
    brainlists::References refs;
    CArmyImpl enemy;

    Sim& Simulation() { return refs.refs.sim; }
    SimArmy* Enemy(CArmyImpl& army,const Sample& d) { return d.Enemy()==1?&army:d.Enemy()==2?&enemy:nullptr; }
    template<class Archive> void Bind(Archive& a,CArmyImpl& army) {
        refs.Bind(a);
        rootplan::Context::Bind(a,&army);
        rootplan::Context::Bind(a,&enemy);
        rootplan::Context::Bind(a,&refs.context.outside);
    }
    static void Preload(CAiBrain& brain,const Sample& d) {
        if (!d.Preload()) return;
        brain.mVictoryCondition="keep";
        auto& state=*brain.mSkirmish;
        state.mPersonality=std::make_unique<CAiPersonality>();
        brain.mPersonality=state.mPersonality.get();
        for (U j=0;j<6;++j) {
            state.mStages[j]=std::make_unique<CTaskStage>();
            brain.mTaskStages[j]=state.mStages[j].get();
        }
        state.mNetworks["old"].reset();
    }
    void Fill(CAiBrain& brain,CArmyImpl& army,const Sample& d) {
        auto& state=*brain.mSkirmish;
        brain.mArmy=d.Army()?&army:nullptr;
        brain.mCurrentEnemy=Enemy(army,d);
        if (d.Profile()) {
            state.mPersonality=std::make_unique<CAiPersonality>();
            brain.mPersonality=state.mPersonality.get();
            brainperson::Fill(*state.mPersonality,Simulation(),d.Personality());
        }
        brain.mCurrentPlan=d.Plan();
        brain.mVictoryCondition=d.Victory();
        refs.Fill(brain.mAttackVectors,brain.mBuildSites,d.Lists());
        brain.mSim=d.Simulation()?&Simulation():nullptr;
        for (U j=0;j<6;++j) if (d.Stage(j)) {
            state.mStages[j]=std::make_unique<CTaskStage>();
            auto* s=brain.mTaskStages[j]=state.mStages[j].get();
            if (d.Task(j)) {
                auto t=std::make_unique<RootPlatoonTask>();
                refs.context.Fill(*t,*s,nullptr,&Simulation(),d.TaskSample(j));
                t->mOwned=true;
                t.release();
            }
            s->mUnk10=d.Flag(j);
        }
        for (U k=0;k<d.Bits();++k) brain.mAttackCategory.mSet.Add(d.Cat(k));
        for (U k=d.Size();k;--k) {
            auto q=std::make_unique<NeuralNetwork>();
            neuralser::Sample data{d.i+11*k};
            CRandomStream random(data.i+0x7565);
            Simulation().mRandom=&random;
            q->Init(Simulation(),"Test",data.Inputs(),data.Hidden(),data.Outputs());
            Simulation().mRandom=nullptr;
            q->SetLinear(data.i&8);
            if (data.i&16) for (auto* l:{&q->mInput,&q->mHidden,&q->mOutput}) {
                l->mUseMomentum=false;
                l->mMomentum=0;
            }
            data.Train(*q,false);
            q->mTrainingCount=data.Counter();
            state.mNetworks.emplace(d.Key(k),std::move(q));
        }
    }
    void Verify(CAiBrain& brain,CArmyImpl& army,const Sample& d) {
        auto& state=*brain.mSkirmish;
        Require(brain.mArmy==(d.Army()?&army:nullptr) && brain.mCurrentEnemy==Enemy(army,d));
        Require(bool(brain.mPersonality)==d.Profile() && brain.mPersonality==state.mPersonality.get());
        if (d.Profile()) brainperson::Verify(*state.mPersonality,Simulation(),d.Personality());
        Require(brain.mCurrentPlan==d.Plan() && brain.mVictoryCondition==d.LoadedVictory());
        refs.Verify(brain.mAttackVectors,brain.mBuildSites,d.Lists());
        Require(brain.mSim==(d.Simulation()?&Simulation():nullptr));
        for (U j=0;j<6;++j) {
            auto* s=brain.mTaskStages[j];
            Require(s==state.mStages[j].get() && bool(s)==d.Stage(j));
            if (!s) continue;
            Require(s->mUnk10==d.Flag(j));
            if (!d.Task(j)) { Require(s->mRunning.Empty() && s->mWaiting.Empty()); continue; }
            auto r=d.TaskSample(j);
            auto* head=r.Waiting()?&s->mWaiting:&s->mRunning;
            Require(!head->Empty() && head->mNext->mNext==head);
            auto* thread=static_cast<CTaskThread*>(head->mNext);
            auto* root=dynamic_cast<RootPlatoonTask*>(thread->mTaskTop);
            Require(root);
            refs.context.Verify(*root,*s,nullptr,&Simulation(),r,true);
        }
        for (U k=0;k<d.Bits();++k) Require(brain.mAttackCategory.mSet.Contains(d.Cat(k)));
        Require(!state.mConditions && !state.mStrategic && !state.mPositionQuery && !brain.mCommandSpending);
        for (U k=1;k<=d.Size();++k) {
            auto* q=brain.FindNeuralNetwork(d.Key(k));
            Require(q && q->mTrainingCount==neuralser::Sample{d.i+11*k}.Counter());
            neuralser::DumpRestored(*q);
        }
        Require(state.mNetworks.size()==d.Size()+U(d.Preload() && d.Version()>=2));
    }
};
} // namespace brainser