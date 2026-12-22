#pragma once
#include "simbeat_fixture.h"
#include "../src/moho/DebugDraw.h"
#include "../src/moho/SimBeat.h"
#include "../src/moho/Sim.h"
#include "../src/moho/CommandDecoder.h"
#include "../src/moho/ClientManager.h"
#include "../src/moho/CommandGroups.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimConsole.h"
#include "../src/moho/EngineStats.h"
#include "../src/moho/Unit.h"

namespace simbeat {
using namespace Moho;
struct Army final : SimArmy {
    CAiReconDBImpl db;
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Probe final : CTask {
    unsigned stage=0;
    Probe() : CTask(nullptr) {}
    int Execute() override { Show(stage);return 1; }
};
struct Listener final : SimBeatListener {
    U index=0;
    void BeatComplete(Sim& s) override { Show(0x910+index);Show(s.mBeatComplete); }
};
struct Native final : SimBeatServices,NavigationGroupPlanner,SimSkirmishUpdates {
    Sim sim;
    SimulationCommandSink receiver{sim};
    CDecoder decode{receiver};
    struct Delivery : CClientManagerImpl {
        CDecoder& decoder;
        explicit Delivery(CDecoder& d) : CClientManagerImpl(0,0,false),decoder(d) {}
        void Broadcast(const CMessage& m) override {
            Check(m.Size()==7 && m.Type()==0);
            Check(decoder.Decode(m));
        }
    } clients{decode};
    CMarshaller send{clients};
    Probe tasks[4];
    Army armies[4];
    Listener listener[3];
    EntityDB db;
    Unit u[units];
    Entity others[maximum-units];
    Entity* entries[maximum]{};
    std::shared_ptr<draw::DebugDraw> previous=std::make_shared<draw::DebugDraw>(),next=std::make_shared<draw::DebugDraw>();
    void BindRules(Sim&) override { Show(0x500); }
    void UpdateArmies() override { Show(0x501); }
    void UpdateQueue40() override { Show(0x502); }
    void UpdateQueue74() override { Show(0x503); }
    void UpdateQueue94() override { Show(0x504); }
    void TickArmy(SimArmy& a) override { Show(0x600+a.mConstant.mIndex); }
    void Tick(float seconds) override { Show(0x700);Show(floats::Bits(seconds)); }
    void UpdatePaths(int tick) override { Show(0x701);Show(unsigned(tick)); }
    void UpdateRecon(IAiReconDB& d,unsigned p) override { Show(0x800+d.Owner()->mConstant.mIndex);Show(p); }
    void AfterRecon() override { Show(0x805); }
    void CleanupUnit(Unit& unit) override { Show(0x806);Show(unit.GetId().value);unit.mUnknown9B1=false; }
    void DestroyEntity(Entity& e) override { Show(0x807);Show(e.mConstant.mEntity.value); }
    void AfterEntities() override { Show(0x900); }
    void UpdateDecals(Sim&) override { Show(0x901); }
    void UpdateChecksum(Sim&) override { Show(0x902); }

    Native(const Trial& v) {
        sim.mEntities=&db;
        sim.mGroupPlanner=this;sim.mBeatServices=this;
        mSkirmish=v.AI()?this:nullptr;
        sim.mBeat=v.beat;sim.mTick=int(v.tick);
        sim.mStopped=v.Stopped();sim.mPausedBy=v.Paused()?2:-1;
        sim.mSingleStep=v.Single();sim.mRequestState=int(v.state);
        sim.mCurrentRequest=previous;sim.mPendingRequest=next;
        SIM_RegisterVariables();
        dynamic_cast<TSimConVar<int>&>(*CSimConCommand::Find("sim_ChecksumPeriod")).Get(sim)=int(v.period);
        CTaskStage* st[]{&sim.mStage958,&sim.mStage96C,&sim.mTaskStage,&sim.mStage994};
        for (U j=0;j<4;++j) {
            tasks[j].stage=stages[j];
            st[j]->NewThread(tasks+j,false);
        }
        for (U j=0;j<v.listen;++j) {
            listener[j].index=j;listener[j].MoveToTailOf(&mListeners);
        }
        for (U j=0;j<v.armies;++j) {
            auto& a=armies[j];a.mConstant.mIndex=j;a.mRecon=&a.db;a.db.mArmy=&a;
            sim.mArmies.push_back(&a);
        }
        for (U j=0;j<maximum;++j) {
            auto& e=*(entries[j]=j<units?static_cast<Entity*>(&u[j]):&others[j-units]);
            e.mSim=&sim;e.mConstant.mEntity.value=v.ids[j];
            e.mPendingCoords.position.x=float(j+1);
            e.mPendingScale=float(2*j+1);
            Check(db.Index(e));
            if (j>=units) continue;
            u[j].mUnknown9B1=(v.retire>>j)&1;
            u[j].mVariable.mUnknown115=(v.dead>>j)&1;
            auto& values=u[j].mUnitVariable.mEconomy;
            for (unsigned k=0;k<9;++k) values[k/3][k%3]=float(j*10+k+1);
        }
        for (U j=0;j<v.changed;++j) entries[v.order[j]]->mDirty.MoveToTailOf(&sim.mDirty);
        for (U j=0;j<v.destroyed;++j) sim.mDestroyed.push_back(entries[v.order[j]]);
        for (U j=0;j<v.destroyed;++j) Check(sim.mDestroyed[j]==entries[v.order[j]]);
        if (v.destroyed) Check(sim.mDestroyed.front()==entries[v.order[0]]);
    }
    void Advance(U delta) { send.Advance(delta); }
    void TraceHeap() {
        auto& q=sim.mDestroyed;
        auto before=[](Entity* a,Entity* b){ return a->mConstant.mEntity.value<b->mConstant.mEntity.value; };
        std::make_heap(q.begin(),q.end(),before);
        std::sort_heap(q.begin(),q.end(),before);
        for (auto* e:q) Show(e->mConstant.mEntity.value);
    }
    void Trace() {
        std::putchar('/');
        RecordFlags(U(sim.mTick),U(sim.mRequestState),sim.mBeatComplete,sim.mTickComplete,sim.mSingleStep);
        Show(U(previous.use_count()));Show(U(next.use_count()));Show(U(sim.mDestroyed.size()));
        for (auto& unit:u) {
            Show(unit.mUnknown9B1);
            for (auto& v:unit.mUnitVariable.mEconomy) for (int i=0;i<3;++i) Show(U(v[i]));
        }
        U seen=0;
        for (auto* p=sim.mDirty.mNext;p!=&sim.mDirty;p=p->mNext) {
            Check(++seen<=maximum && p->mNext->mPrev==p);
            auto& e=*static_cast<Entity::DirtyLink*>(p)->entity;
            Show(e.mConstant.mEntity.value);
            Show(U(e.mVariable.mTransform28.position.x));
            Show(U(e.mVariable.mTransform44.position.x));
            Show(U(e.mVariable.mUnknown60));
        }
        auto* stat=EngineStats::Get().GetItem("Tick",false);
        Show(stat ? U(stat->mValue.load()):0);
    }
};
} // namespace simbeat
