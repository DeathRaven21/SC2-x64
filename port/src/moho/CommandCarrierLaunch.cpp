#include "CommandCarrierLaunch.h"
#include "AiTransport.h"
#include "CommandCarrierRetrieve.h"
#include "CommandMove.h"
#include "CommandTaskFactory.h"
#include "EntityDB.h"
#include "EntityScript.h"
#include "IssueCommand.h"
#include "LuaVectorMath.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitMotion.h"

namespace Moho {
namespace {
constexpr auto unloading=1LL<<UNITSTATE_TransportUnloading;
} // namespace

CUnitCarrierLaunch::CUnitCarrierLaunch(CCommandTask& parent,const NavigationGoal& goal,
                                       const UnitSet& units)
    : CCommandTask(parent),mGoal(goal) {
    for (auto* entity:units.mMembers) {
        auto* u=entity ? entity->AsUnit():nullptr;
        if (!u || u->IsDead() || u==mUnit) continue;
        if (auto* carrier=u->mUnit77C.Get()) {
            // Selecting another carrier's passenger suppresses the implicit
            // launch of all aircraft on this one.
            mSelected=true;
            if (carrier==mUnit) mRemaining.Insert(u);
        }
    }
    if (auto* db=mUnit->mSim->mEntities) mRemaining.MoveToTailOf(&db->mEntitySets);
    mUnit->mUnitVariable.mUnknown20|=unloading;
}

CUnitCarrierLaunch::~CUnitCarrierLaunch() {
    if (mUnit) mUnit->mUnitVariable.mUnknown20&=~unloading;
}

int CUnitCarrierLaunch::Execute() {
    auto& carrier=*mUnit;
    auto& transport=*carrier.mTransport;
    switch (mUnknown24) {
    case 0:
        if (mSelected && mRemaining.mMembers.empty()) return kTaskDone;
        if (!mSelected) mRemaining=transport.Stored();
        new CUnitCarrierRetrieve(*this,{});
        mUnknown24=carrier.HasCategory("TRANSPORTATION") ? 1:2;
        return 1;
    case 1:
        if (carrier.HasUnitMotion()) {
            mGoal.layer=LAYER_Land;
            CreateMoveTask(*this,mGoal,nullptr,false);
        }
        ++mUnknown24;
        return kTaskAgain;
    case 2: {
        auto& fp=*carrier.GetFootprint();
        SOCellPos cell{std::int16_t(mGoal.area.x0),std::int16_t(mGoal.area.y0)};
        auto point=cell.Center(*carrier.mSim->mMap,fp.mOccupancyCaps,fp.mSizeX,fp.mSizeZ);
        SUnitCommand guard(UNITCOMMAND_Guard);
        guard.mTarget={STITARGET_Position,{0xf0000000u},point};
        guard.SetFormation(0,ZeroQuaternionf(),1);
        UNIT_IssueCommand(*carrier.mSim,guard,mRemaining,true,UNIT_CanIssueCommand);
        ++mUnknown24;
        transport.ResetPickup();
        return kTaskAgain;
    }
    case 3: {
        if (mRemaining.mMembers.empty()) {
            ++mUnknown24;
            return 3;
        }
        auto& unit=*mRemaining.mMembers[0]->AsUnit();
        CallEntityMethod(carrier,"OnTransportUnloadUnit",&unit);
        auto pose=transport.LaunchFromStorage(unit);
        unit.SetPending(pose,1.f);
        unit.ApplyPending();
        unit.ApplyPending();
        mRemaining.Erase(&unit);
        auto velocity=draw::RotateZ(pose.rotation)*unit.GetUnitBlueprint()->mAir.mMaxAirspeed;
        unit.mUnitMotion->SetLaunch(pose.rotation,velocity);
        return 3;
    }
    case 4: return kTaskDone;
    default: return 1;
    }
}

CCommandTask* CommandTaskFactory::CarrierLaunch(CCommandTask& parent,const NavigationGoal& goal,
                                                const CommandUnits& units) {
    return new CUnitCarrierLaunch(parent,goal,units);
}
} // namespace Moho
