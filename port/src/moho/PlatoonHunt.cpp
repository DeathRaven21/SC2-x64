#include "PlatoonHunt.h"
#include "AiMarker.h"
#include "AiReconDB.h"
#include "AiSkirmishStrategicManager.h"
#include "BoundsTree.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "PlatoonOrders.h"
#include "PointVector.h"
#include "PlatoonTeleport.h"
#include "ReconBlip.h"
#include "STIMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <stdexcept>

namespace Moho {
namespace {
float HorizontalSq(const gpg::Vector3& a,const gpg::Vector3& b) {
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z;
}
} // namespace

// 0x966ec0. The first marker is always accepted. The 50-unit exclusion
// only applies to replacements, even when the first is already too close.
gpg::Vector3 AiSkirmishStrategicManager::NavalHuntPosition(gpg::Vector3 from) const {
    const auto markers=mBrain->mSim->mGraphs->Markers(MARKERTYPE_NavalArea);
    const AiMarker* pick=nullptr;
    float best=0;
    for (const auto& marker:markers) {
        float d=HorizontalSq(from,marker.mPosition);
        if (!pick || (d>2500.f && d<best)) {
            pick=&marker;
            best=d;
        }
    }
    return pick ? pick->mPosition:gpg::Vector3{};
}

// 0x8db740 and 0x8dc090
PlatoonHuntTask::PlatoonHuntTask(PlatoonTask& parent) : PlatoonTask(&parent) {
    auto* squad=mPlatoon->GetSquad(SQUADCLASS_Attack);
    if (!squad) throw std::logic_error("hunt requires an attack squad");
    squad->mTargetPriorities.clear();
    squad->mTargetPriorities.push_back(mPlatoon->mSim->mRules->ParseCategory("ALLUNITS"));
    mSearchRadius=squad->MaxRange();
}

bool PlatoonHuntTask::AttackContact() {
    auto& p=*mPlatoon;
    auto* target=p.FindTarget(SQUADCLASS_Attack,ALLIANCE_Enemy,true,PlatoonPosition(p),mSearchRadius);
    if (!target || target->IsDead()) return false;
    auto* contact=p.mArmy->GetRecon()->FindBlip(target);
    auto index=p.mArmy->mConstant.mIndex;
    if (!contact || index>=contact->mPerArmy.size() || (contact->mPerArmy[index].mFlags&64u))
        return false;
    mMoving=false;
    if (auto* squad=p.GetSquad(SQUADCLASS_Attack)) squad->Stop();
    auto point=contact->mVariable.mTransform28.position;
    AttackPlatoon(p,*contact,SQUADCLASS_Attack);
    AggressiveMovePlatoon(p,point);
    mGoal={};
    return true;
}

// Land hunts read the current enemy start before sampling alternatives.
// Transport attacks can select another army even without a current enemy.
bool SelectPlatoonStart(CPlatoon& p,gpg::Vector3& goal,bool allowFallback) {
    auto* enemy=p.mArmy->GetBrain()->mCurrentEnemy;
    if (!enemy && !allowFallback) return false;
    auto pos=enemy ? enemy->GetStartPosition():Vector2f{};
    bool previous=draw::CompareVectorBytes(goal,{})!=0;
    if (!enemy || (previous && pos.x==goal.x && pos.y==goal.z)) {
        point_vector::Points choices;
        const auto armies=p.mSim->mArmies;
        for (auto* army:armies) {
            if (!army || army->mConstant.mIndex==p.mArmy->mConstant.mIndex || army->mVariable.mUnknown160)
                continue;
            auto v=army->GetStartPosition();
            if (!previous || v.x!=goal.x || v.y!=goal.z)
                point_vector::Insert(choices,choices.size(),1,v);
        }
        if (choices.empty()) return false;
        auto n=p.mSim->mRandom->mTwister.Integer(0,unsigned(choices.size()));
        pos=choices[n];
    }
    goal={pos.x,float(p.mSim->mMap->TerrainHeight(pos.x,pos.y)),pos.y};
    return true;
}

int PlatoonHuntTask::Hunt(bool naval) {
    switch (mPhase) {
    case 0:
        mPhase=AttackContact()?2:1;
        return kTaskAgain;
    case 1: {
        auto& p=*mPlatoon;
        if (!mMoving || (draw::CompareVectorBytes(mGoal,{}) &&
                         HorizontalSq(mGoal,PlatoonPosition(p))<25.f)) {
            bool selected;
            if (naval) {
                auto* manager=p.mArmy->GetBrain()->GetStrategicManager();
                mGoal=manager->NavalHuntPosition(PlatoonPosition(p));
                selected=draw::CompareVectorBytes(mGoal,{})!=0;
            } else selected=SelectPlatoonStart(p,mGoal,false);
            if (selected) {
                if (auto* squad=p.GetSquad(SQUADCLASS_Attack)) squad->Stop();
                AggressiveMovePlatoon(p,mGoal);
                mMoving=true;
            }
        }
        ++mPhase;
        return kTaskAgain;
    }
    case 2:
        mPhase=0;
        return 30;
    default:
        return 1;
    }
}
} // namespace Moho
