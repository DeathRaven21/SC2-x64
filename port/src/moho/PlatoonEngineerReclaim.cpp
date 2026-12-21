#include "PlatoonEngineerReclaim.h"
#include "AiMarker.h"
#include "AiNavigator.h"
#include "AiSkirmishBase.h"
#include "AiSkirmishBaseState.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "BuildOccupancy.h"
#include "CAiBrain.h"
#include "GameSort.h"
#include "IssueCommand.h"
#include "NavigationGoal.h"
#include "PathSearch.h"
#include "PlatoonCapture.h"
#include "PlatoonNavigation.h"
#include "PlatoonOrders.h"
#include "PlatoonTeleport.h"
#include "Prop.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <climits>
#include <stdexcept>

namespace Moho {
namespace {
float Distance(const Entity& e,gpg::Vector3 point) {
    auto& pos=e.mVariable.mTransform28.position;
    float x=pos.x-point.x,z=pos.z-point.z;
    return z*z+x*x;
}
int Cell(float f) { return f>=-0x1p31f && f<0x1p31f?int(f):INT_MIN; }

Entity* FindTarget(CPlatoon& platoon,Unit& builder,gpg::Vector3 center,float radius,bool adjust) {
    auto& sim=*platoon.mSim;
    if (!sim.mOccupancy) throw std::logic_error("reclaim search requires a spatial database");
    auto area=SpatialArea::FromRect(gpg::Rect2f{
        center.x-radius,center.z-radius,center.x+radius,center.z+radius});
    gpg::fastvector_n<Entity*,20> hits;
    sim.mOccupancy->QueryArea(area,0x200,hits);
    SortReclaimTargets(hits.begin(),hits.end(),int(hits.size()),builder.GetPosition());
    if (!hits.empty()) StopPlatoon(platoon,AllAssignedSquads);
    for (auto* hit:hits) {
        auto* prop=hit->AsProp();
        if (!prop || 0.f>=prop->mReclaimMass) continue;
        const auto& p=prop->mVariable.mTransform28.position;
        bool connected=UnitCanPathTo(builder,Cell(p.x),Cell(p.z));
        bool adjusted=false;
        if (adjust) {
            auto goal=TruncatedCell(p);
            adjusted=AdjustPathCell(sim,builder.mUnitVariable.mPathMove,goal,254,7);
        }
        if (connected || adjusted) return hit;
    }
    return nullptr;
}

void Reclaim(Sim& sim,UnitSet& units,Entity* target) {
    SCommandTarget destination(target);
    SUnitCommand order(UNITCOMMAND_Reclaim);
    order.mTarget=destination.Snapshot();
    UNIT_IssueCommand(sim,order,units,false,UNIT_CanIssueCommand);
}
} // namespace

bool ReclaimDistance::operator()(const Entity* a,const Entity* b) const {
    return Distance(*b,point)>Distance(*a,point);
}

void SortReclaimTargets(Entity** first,Entity** last,int budget,gpg::Vector3 center) {
    GameSort(first,last,budget,ReclaimDistance{center});
}

PlatoonEngineerPatrolTask::PlatoonEngineerPatrolTask(PlatoonTask& parent)
    : PlatoonTask(&parent),mBuilder(FirstLiveMember(*mPlatoon)) {}             // 0x8cf7b0

int PlatoonEngineerPatrolTask::Execute() {
    auto* unit=mBuilder.Get();
    if (!unit || unit->IsDead()) return kTaskDone;
    if (!mPhase) {
        UnitSet units;
        units.Insert(unit);
        auto* base=unit->mSkirmishBase;
        if (!base) return kTaskDone;
        // The original compares the string's buffer address with the
        // INITIAL literal, so even a base named INITIAL uses half radius.
        auto* target=FindTarget(*mPlatoon,*unit,base->mPosition,.5f*base->mState->mRadius,false);
        if (!target) mPhase=2;
        else {
            ++mPhase;
            Reclaim(*mSim,units,target);
            mPosition=unit->GetPosition();
        }
        return 10;
    }
    if (mPhase==1) {
        if (unit->HasState(29)) return kTaskDone;
        if (!draw::CompareVectorBytes(mPosition,unit->GetPosition())) {
            if (unit->mNavigator) (void)unit->mNavigator->CurrentGoal();
            if (++mStationary>=10) {
                ++mPhase;
                return kTaskAgain;
            }
        }
        mPosition=unit->GetPosition();
        return 10;
    }
    if (mPhase==2) {
        auto members=mPlatoon->Units();
        for (auto* member:members.mMembers) {
            auto& u=*static_cast<Unit*>(member);
            if (u.mSkirmishBase) u.mSkirmishBase->UnitIdle(u);
        }
        return kTaskDone;
    }
    return 1;
}

PlatoonEngineerReclaimTask::PlatoonEngineerReclaimTask(PlatoonTask& parent)
    : PlatoonTask(&parent),mBuilder(FirstLiveMember(*mPlatoon)) {}             // 0x8d0190

int PlatoonEngineerReclaimTask::Execute() {
    auto* unit=mBuilder.Get();
    if (!unit || unit->IsDead()) return kTaskDone;
    if (!mPhase) {
        UnitSet units;
        units.Insert(unit);
        auto* target=FindTarget(*mPlatoon,*unit,unit->GetPosition(),100.f,true);
        if (!target) {
            mPhase=2;
            return 10;
        }
        mTarget.Set(target);
        ++mPhase;
        Reclaim(*mSim,units,target);
        mPosition=unit->GetPosition();
        return 50;
    }
    if (mPhase==1) {
        auto* target=mTarget.Get();
        if (target && !target->mUnknown1A1) return 20;
        mPhase=0;
        return 10;
    }
    if (mPhase==2) {
        auto& army=*mPlatoon->mArmy;
        auto* brain=army.GetBrain();
        auto* manager=brain ? brain->GetStrategicManager():nullptr;
        auto* base=manager ? manager->NearestActive(unit->GetPosition()):nullptr;
        if (!base || !mSim->mGraphs) throw std::logic_error("missing engineer return base or markers");
        auto rally=mSim->mGraphs->Nearest("RallyPoint",base->mPosition);
        StopPlatoon(*mPlatoon,AllAssignedSquads);
        if (draw::CompareVectorBytes(rally,{}))
            MovePlatoon(*mPlatoon,rally,false,false,AllAssignedSquads,true);
        if (auto* old=unit->mSkirmishBase) old->UnitDestroyed(*unit);
        if (auto* pool=army.FindPlatoon("ArmyPool")) mPlatoon->TransferTo(*pool);
        base->UnitCompleted(*unit);
        return kTaskDone;
    }
    return 1;
}
} // namespace Moho
