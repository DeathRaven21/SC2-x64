#include "AiSkirmishEvent.h"
#include "AiTeamVector.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "InfluenceMap.h"
#include "Sim.h"
#include "SimArmy.h"
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
SimArmy& Member(SimArmy& caller,unsigned index) {
    auto* sim=caller.GetSim();
    if (!sim || index>=sim->mArmies.size() || !sim->mArmies[index])
        throw std::logic_error("invalid skirmish team member");
    return *sim->mArmies[index];
}
std::int16_t Threat(SimArmy& caller,const Vector2f& p,unsigned army) {
    auto* map=caller.GetInfluenceMap();
    if (!map) throw std::logic_error("missing skirmish team influence map");
    return map->ThreatAt({p.x,0,p.y},50,false,THREATTYPE_Overall,int(army));
}
} // namespace

void AiSkirmishTeamManager::Initialize(SimArmy& army) {
    mLeader=army.mConstant.mIndex;
    mTarget=~0u;
    mAlerts.clear();
    mTargets.clear();
    mArmies.clear();
    for (auto* member:army.GetAllies()) {
        if (!member) throw std::logic_error("missing skirmish ally");
        if (!member->IsHuman()) mArmies.push_back(member->mConstant.mIndex);
    }
    mArmies.push_back(mLeader);
}

void AiSkirmishTeamManager::SelectLeader(SimArmy& caller) {
    const auto pos=caller.GetStartPosition();
    std::int16_t best=0;
    unsigned next=~0u;
    for (auto army:mArmies) {
        if (Member(caller,army).mVariable.mUnknown160) continue;
        const auto value=std::int16_t(-int(Threat(caller,pos,army)));
        if (best<0 || value>best) {
            best=value;
            next=army;
        }
    }
    mLeader=next;
}

void AiSkirmishTeamManager::SelectTarget(SimArmy& caller) {
    auto* brain=caller.GetBrain();
    if (!brain || !brain->mSim) throw std::logic_error("missing skirmish team brain");
    const auto armies=brain->mSim->mArmies;
    const auto pos=caller.GetStartPosition();
    auto* strategy=brain->GetStrategicManager();
    const bool weak=strategy && strategy->mTargetPreference==ESKIRMISHTARGPREF_Weakest;
    mTargets.clear();
    SimArmy* closest=nullptr;
    float nearest=-1;
    std::int16_t maximum=-1;
    for (auto* candidate:armies) {
        if (!candidate) throw std::logic_error("missing skirmish opponent");
        auto index=candidate->mConstant.mIndex;
        if (index==caller.mConstant.mIndex || caller.IsAlly(index) || caller.IsNeutral(index) ||
            candidate->mVariable.mUnknown160) continue;
        const auto start=candidate->mVariable.mPoint164;
        float x=start.x-pos.x,z=start.y-pos.y;
        float distance=std::sqrt(x*x+z*z);
        auto value=Threat(caller,pos,index);
        if (maximum==-1 || value>maximum) maximum=value;
        if (!closest || nearest>distance) {
            closest=candidate;
            nearest=distance;
        }
        AppendTeamEntry(mTargets,{candidate,value,distance,0});
    }
    float current=-1;
    for (auto& t:mTargets) {
        if (weak && t.army==closest && double(maximum)*0.65>=t.threat &&
            (t.threat>1 || mTargets.size()==1)) {
            // The original reads the uninitialized score before applying
            // the bonus. New target records start with a defined zero.
            if (t.army->mConstant.mIndex==mTarget) current=t.score;
            t.score=100;
        } else {
            t.score=float(t.threat)/t.distance;
            if (t.army->mConstant.mIndex==mTarget) current=t.score;
        }
    }
    float best=-1;
    SimArmy* selected=nullptr;
    for (const auto& t:mTargets) {
        // The index-zero case bypasses both comparisons on every pass.
        if (mTarget==0 || (t.score>best && t.score>current*1.5f)) {
            selected=t.army;
            best=t.score;
        }
    }
    if (!selected || selected->mConstant.mIndex==mTarget) return;
    mTarget=selected->mConstant.mIndex;
    for (auto army:mArmies) {
        auto& member=Member(caller,army);
        if (!member.mVariable.mUnknown160) {
            if (auto* self=member.GetBrain()) self->mCurrentEnemy=selected;
        }
    }
}
} // namespace Moho
