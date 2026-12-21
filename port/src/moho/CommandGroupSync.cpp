#include "CommandGroupSync.h"
#include "AiNavigator.h"
#include "BlueprintType.h"
#include "CommandBuild.h"
#include "CommandGroups.h"
#include "CommandTaskFactory.h"
#include "NavigationAgent.h"
#include "NavigationGoal.h"
#include "Sim.h"
#include "Unit.h"
#include "gpg/Archive.h"
#include <cstring>

namespace Moho {
CUnitGroupSyncTask::CUnitGroupSyncTask(CCommandTask* parent,Unit& unit,Sim& sim,
                                       const gpg::Vector3& target)
    : CCommandTask(parent?parent->mThread:nullptr,&unit,&sim,parent?&parent->mResult:nullptr),
      mCell(TruncatedCell(target)) {}

CUnitGroupSyncTask::~CUnitGroupSyncTask() {
    if (mUnit && mUnit->mNavigator) mUnit->mNavigator->ClearSyncCell();
}

CUnitGroupSyncTask* CreateGroupSyncTask(CCommandTask* parent,Unit& unit,Sim& sim,
                                         const gpg::Vector3& target) {
    return new CUnitGroupSyncTask(parent,unit,sim,target);
}

CCommandTask* CommandTaskFactory::GroupSync(CCommandTask* parent,Unit& unit,Sim& sim,
                                             const gpg::Vector3& target) {
    auto* task=CreateGroupSyncTask(parent,unit,sim,target);
    if (task->mThread) return task;
    // The secondary return value is discarded. An immediate command has
    // no thread to own the sync child and cannot execute it. Dispose it
    // without clearing a navigator cell it never registered.
    task->mUnit=nullptr;
    delete task;
    return nullptr;
}

bool CUnitGroupSyncTask::Ready() const {
    auto* agent=mUnit->mNavigationAgent;
    auto group=agent?agent->mGroup.lock():nullptr;
    auto* order=mUnit->mCommandQueue?mUnit->mCommandQueue->Front():nullptr;
    if (!group || !order) return false;
    for (auto* entity:order->mUnits.mMembers) {
        auto* other=entity?entity->AsUnit():nullptr;
        if (!other || other==mUnit) continue;
        auto* peer=other->mNavigationAgent;
        if (!peer || peer->mGroup.lock()!=group) continue;
        auto* nav=other->mNavigator;
        if (!nav || !nav->HasSyncCell()) return false;
        auto cell=nav->GetSyncCell();
        if (cell.x!=mCell.x || cell.z!=mCell.z) {
            LeaveCommandGroup(*other);
            return false;
        }
    }
    group->mFlags&=~1u;
    return true;
}

int CUnitGroupSyncTask::Execute() {
    auto* agent=mUnit?mUnit->mNavigationAgent:nullptr;
    auto group=agent?agent->mGroup.lock():nullptr;
    if (!group) return kTaskDone;
    if (mUnknown24==0) {
        if (!mUnit->mNavigator) return kTaskDone;
        mUnit->mNavigator->SetSyncCell(mCell);
        ++mUnknown24;
    }
    if (mUnknown24!=1) return kTaskDone;
    unsigned tick=unsigned(mSim->mTick);
    bool ready=group->SyncReady();
    if (group->SyncTick()<tick) {
        ready=Ready();
        group->SetSyncReady(ready);
        group->SetSyncTick(tick);
    }
    if (ready) ++mUnknown24;
    return 1;
}

namespace {
using namespace gpg;
using Task=CUnitGroupSyncTask;
void Load(ReadArchive* archive,void* p,int,RRef*) {                           // 0x6e0470, 0x6e09f0
    auto& task=*static_cast<Task*>(p);
    RRef owner{};
    archive->Read(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    unsigned packed;
    archive->ReadUInt(&packed);
    static_assert(sizeof(packed)==sizeof(task.mCell));
    std::memcpy(&task.mCell,&packed,sizeof(packed));
}
void Save(WriteArchive* archive,void* p,int,RRef*) {                          // 0x6e0480, 0x6e0a50
    auto& task=*static_cast<Task*>(p);
    RRef owner{};
    archive->Write(RTYPE_Of<CCommandTask>(),static_cast<CCommandTask*>(&task),&owner);
    unsigned packed;
    std::memcpy(&packed,&task.mCell,sizeof(packed));
    archive->WriteUInt(packed);
}
} // namespace

void COMMAND_RegisterGroupSyncTask() {
    COMMAND_RegisterBuildTasks();
    static BlueprintType<Task> type("CUnitGroupSyncTask",".?AVCUnitGroupSyncTask@Moho@@",
        [](auto& t) { t.Defaults(); t.template Base<CCommandTask>(); });
    static SerSaveLoadHelper<Task> fields(Load,Save);
}
} // namespace Moho
