#include "CommandUnloadUnits.h"
#include "AiNavigator.h"
#include "AiTransport.h"
#include "CommandDestination.h"
#include "CommandMove.h"
#include "CommandPath.h"
#include "CommandTaskFactory.h"
#include "EntityDB.h"
#include "EntityScript.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitMotion.h"
#include "UnitWarp.h"

namespace Moho {
namespace {
constexpr auto unloading=1LL<<UNITSTATE_TransportUnloading;
constexpr float unloadRadius=2.5f;                                            // 0x1520538
} // namespace

CUnitUnloadUnits::CUnitUnloadUnits(CCommandTask& parent,const NavigationGoal& goal,
                                   const UnitSet& requested,CUnitCommand* command)
    : CCommandTask(parent),mGoal(goal),mRequested(requested),mCommand(command) {}

CUnitUnloadUnits::~CUnitUnloadUnits() {
    if (!mUnit) return;
    CallEntityMethod(*mUnit,"OnStopTransportUnloading");
    mUnit->mUnitVariable.mUnknown20&=~unloading;
    mUnit->mVariable.mUnknown116=true;
}

void CUnitUnloadUnits::SelectPassengers() {
    if (auto* db=mUnit->mSim->mEntities) mSelected.MoveToTailOf(&db->mEntitySets);
    for (auto* e:mRequested.mMembers) {
        auto* u=e?e->AsUnit():nullptr;
        if (!u || u->IsDead() || u==mUnit) continue;
        if (auto* owner=u->mUnit77C.Get()) {
            // A selection belonging entirely to other transports orders
            // this one to leave all its passengers aboard.
            mRestricted=true;
            if (owner==mUnit) mSelected.Insert(u);
        }
    }
    mRequested.mMembers.ResetStorage();
    mUnit->mUnitVariable.mUnknown20|=unloading;
    if (mUnit->HasUnitMotion() && mUnit->mNavigator) mUnit->mNavigator->AbortMove(true);
}

int CUnitUnloadUnits::Execute() {
    if (!mUnknown24) {
        SelectPassengers();
        ++mUnknown24;
    }
    if (mUnit->mAttachedEntities.empty() || (mRestricted && mSelected.mMembers.empty()))
        return kTaskDone;
    switch (mUnknown24) {
    case 1:
        if (mUnit->HasUnitMotion()) {
            const auto& fp=*mUnit->GetFootprint();
            gpg::Vector3 center{float(std::int16_t(mGoal.area.x0))+fp.mSizeX*.5f,0,
                                float(std::int16_t(mGoal.area.y0))+fp.mSizeZ*.5f};
            if (!mThread) throw std::logic_error("unload movement requires a parent task thread");
            CreateMoveWithinTask(*this,center,unloadRadius);
        }
        ++mUnknown24;
        return kTaskAgain;
    case 2: {
        CallEntityMethod(*mUnit,"OnStartTransportUnloading");
        auto& transport=*mUnit->mTransport;
        // Detaching modifies the live cargo and may invoke Lua.
        auto passengers=mSelected.mMembers.empty()?transport.GetCargo(false):mSelected;
        for (auto* e:passengers.mMembers) {
            auto* u=e?e->AsUnit():nullptr;
            if (!u) continue;
            auto point=mUnit->GetPosition();
            auto cell=TruncatedCell(point);
            if (!PathAllowed(*mSim,cell.x,cell.z,*u,0xff) ||
                !AdjustCommandDestination(*u,point,{},mUnit->mArmy->Flag194(),0)) continue;
            transport.RemoveFromStorage(*u);
            WarpUnitToPose(*u,{u->GetTransform().rotation,point});
        }
        if (mUnit->mUnknown9AF && mUnit->mUnitMotion)
            mUnit->mUnitMotion->SetDestination(mUnit->GetPosition(),{},LAYER_Air);
        ++mUnknown24;
        return kTaskAgain;
    }
    case 3: return kTaskDone;
    default: return 1;
    }
}

CCommandTask* CommandTaskFactory::UnloadUnits(CCommandTask& parent,const NavigationGoal& goal,
                                              const CommandUnits& units,CUnitCommand* command) {
    return new CUnitUnloadUnits(parent,goal,units,command);
}
} // namespace Moho
