#include "SimBeat.h"
#include "SimPrecision.h"
#include "AiReconDB.h"
#include "AiSkirmishGlobalUtility.h"
#include "CommandGroups.h"
#include "NavigationPaths.h"
#include "EntityDB.h"
#include "DecalBuffer.h"
#include "SimulationControl.h"
#include "ReconBlip.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimChecksum.h"
#include "SimLog.h"
#include "SimOverlayCommand.h"
#include "SimulationTime.h"
#include "StatValues.h"
#include <algorithm>
#include <mutex>
#include <stdexcept>

namespace Moho {
namespace {
using Link=gpg::DListNode;
Entity& DirtyEntity(Link* node) { return *static_cast<Entity::DirtyLink*>(node)->entity; }
unsigned Id(const Entity& e) { return e.mConstant.mEntity.value; }

// Move nodes from the right run in front of the current left node.
// An equal ID consumes the left node first, retaining insertion order.
void Merge(Link* left,std::size_t n,std::size_t m) {                          // 0x88c890
    auto* right=left;
    for (std::size_t i=0;i<n;++i) right=right->mNext;
    while (n && m) {
        if (Id(DirtyEntity(right))<Id(DirtyEntity(left))) {
            auto* next=right->mNext;
            right->MoveToTailOf(left);
            right=next;
            --m;
        } else {
            left=left->mNext;
            --n;
        }
    }
}

void BeginTick(Sim& sim) {
    auto& stats=EngineStats::Get();
    std::unique_lock lock(stats.mMutex);
    PulseStats(*stats.Root(),STAT_PULSE_TICK);
    sim.mTick=int(unsigned(sim.mTick)+1);
    SIM_Log(sim,"  tick number %d\n",sim.mTick);
    static StatItem* item=nullptr;
    static std::uint64_t generation=0;
    if (!item || stats.mRemovalGeneration!=generation) {
        bool created=false;
        item=stats.FindUnlocked("Tick",true,&created);
        if (created) item->SetType(STAT_TYPE_INT);
        SetStatMode(*item,STAT_PULSE_NONE);
        generation=stats.mRemovalGeneration;
    }
    item->mValue.store(sim.mTick);                                            // 0x885ee0
}

void ResetTickEconomy(Unit& u) {                                             // 0x79f410
    u.mUnitVariable.mEconomy[1]={};
    u.mUnitVariable.mEconomy[0]={};
}

void RunTick(Sim& sim,SimBeatServices& driver) {
    if (!sim.mGroupPlanner || !sim.mEntities || sim.mArmies.empty())
        throw std::logic_error("active simulation tick requires a planner, entities and armies");
    BeginTick(sim);
    switch (sim.mRequestState) {
    case 1: sim.mRequestState=4; break;
    case 4: sim.mRequestState=5; break;
    case 2: sim.mRequestState=6; break;
    case 3: sim.mRequestState=7; break;
    case 6: case 7: sim.mRequestState=0; break;
    }
    for (auto [id,e]:sim.mEntities->Units())
        if (auto* u=e->AsUnit(); u && !u->IsDead()) ResetTickEconomy(*u);
    if (sim.mSkirmish) {
        sim.mSkirmish->Update();
    } else if (auto* skirmish=driver.mSkirmish) {
        skirmish->UpdateArmies();
        skirmish->UpdateQueue40();
        skirmish->UpdateQueue74();
        skirmish->UpdateQueue94();
    }
    for (unsigned i=0;i<sim.mArmies.size();++i) driver.TickArmy(*sim.mArmies[i]);
    sim.mTaskStage.Tick();
    sim.mStage994.Tick();
    sim.mStage96C.Tick();
    sim.mGroupPlanner->Tick(SecondsPerTick);
    if (sim.mPathGrids && sim.mPathGrids->service)
        sim.mPathGrids->service->Update(unsigned(sim.mTick));
    else driver.UpdatePaths(sim.mTick);
    sim.mStage958.Tick();
    SyncReconBlips(sim);

    const unsigned period=unsigned(sim.mArmies.size());
    if (!period) throw std::logic_error("no armies remain during recon update");
    const unsigned active=unsigned(sim.mTick)%period;
    for (unsigned i=0;i<sim.mArmies.size();++i) {
        auto* db=sim.mArmies[i]->GetRecon();
        if (!db) throw std::logic_error("missing army recon database");
        driver.UpdateRecon(*db,i==active ? period:0);
    }
    driver.AfterRecon();
    for (auto [id,e]:sim.mEntities->Units())
        if (auto* u=e->AsUnit(); u && u->mUnknown9B1) driver.CleanupUnit(*u);
    for (auto* p=sim.mDirty.mNext;p!=&sim.mDirty;p=p->mNext)
        DirtyEntity(p).ApplyPending();
    sim.mCurrentRequest=std::move(sim.mPendingRequest);
    sim.mTickComplete=true;
    sim.mSingleStep=false;
}
} // namespace

void SimBeatServices::UpdateDecals(Sim& sim) {
    if (sim.mControl && sim.mControl->decals) sim.mControl->decals->Update();
}

SimBeatServices::~SimBeatServices() {
    while (!mListeners.Empty()) mListeners.mNext->Unlink();
}

void SIM_SortDirtyEntities(Sim& sim) {
    auto* end=&sim.mDirty;
    std::size_t total=0;
    // Build sorted runs from the back of the ring in powers of two.
    for (auto* before=end->mPrev;before!=end;) {
        before=before->mPrev;
        for (std::size_t width=1;total&width;width*=2) Merge(before->mNext,width,width);
        ++total;
    }
    // 0x889330 takes two low bits at a time and always starts from the
    // list head. For an unpaired final bit it merges the entire prefix.
    // The resulting order can differ from a conventional stable sort.
    auto pending=total;
    while (pending) {
        auto left=pending&-pending;
        pending^=left;
        auto right=pending&-pending;
        pending^=right;
        if (!right) {
            right=left;
            left=total-right;
            if (!left) break;
        }
        Merge(end->mNext,left,right);
    }
}

void SIM_Advance(Sim& sim,unsigned /*delta*/) {
    SimPrecision precision;
    auto* driver=sim.mBeatServices;
    if (!driver) throw std::logic_error("missing simulation beat services");
    SIM_Log(sim,"********** beat %d **********\n",int(sim.mBeat));
    if (!sim.mDebugOverlays.empty()) SIM_BindDebugOverlays(sim);
    driver->BindRules(sim);
    // A single invocation advances at most one tick. The original consumes
    // the four-byte parameter without using it to repeat or scale any stage.
    if (!sim.mStopped && (sim.mPausedBy==-1 || sim.mSingleStep)) RunTick(sim,*driver);
    if (!sim.mDestroyed.empty()) {
        auto& pending=sim.mDestroyed;
        std::sort(pending.begin(),pending.end(),[](Entity* a,Entity* b){return Id(*a)<Id(*b);});
        while (!pending.empty()) {
            auto* e=pending.front();
            pending.pop_front();
            driver->DestroyEntity(*e);
        }
    }
    SIM_SortDirtyEntities(sim);
    driver->AfterEntities();
    driver->UpdateDecals(sim);
    auto period=SIM_ChecksumPeriod(sim);
    if (sim.mBeat%period==0) driver->UpdateChecksum(sim);
    auto* end=&driver->mListeners;
    for (auto* listener=end->mNext;listener!=end;listener=listener->mNext)
        static_cast<SimBeatListener*>(listener)->BeatComplete(sim);
    sim.mBeatComplete=true;
}
} // namespace Moho
