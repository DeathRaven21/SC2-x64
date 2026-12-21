#include "PlatoonNeuralDecision.h"
#include "CAiBrain.h"
#include "CommandLine.h"
#include "PlatoonNeuralOrders.h"
#include "PlatoonNeuralRetreat.h"
#include "PlatoonSurfaceOrders.h"
#include "PlatoonNeuralSettings.h"
#include "PlatoonTask.h"
#include "RandomStream.h"
#include "Sim.h"
#include "SimArmy.h"
#include "SimLog.h"
#include "gpg/Log.h"
#include <cstdio>
#include <stdexcept>

namespace Moho {
namespace {
struct ActionLabel {
    const char* debug;
    const char* target;
    const char* log;
};
constexpr ActionLabel airActions[]{
    {"Weakest","Weakest","WeakestEnemy"},
    {"Closest","Closest","ClosestEnemy"},
    {"Highest Value","Highest","HighestValueEnemy"},
    {"Resource","Resource","ResourceStructure"},
    {"Shield","Shield","Shield"},
    {"Commander","ACU","Commander"},
    {"Defense","Defense","Defense"},
    {"Structure","Structure","Structure"},
    {"Mobile Air","Air","MobileAirUnit"},
    {"Mobile Surface","Surface","MobileSurfaceUnit"},
    {"Engineer","Engineer","Engineer"},
    {"AA","AA","AADefense"}
};

void Announce(Sim& sim,const char* action) {
    if (NeuralSetting<bool>(sim,"AI_AnnounceNeuralAirWeights"))
        gpg::LOG_Printf("*AI DEBUG: PlatoonNeuralAirAttack - %s -- Tick = %i",action,sim.mTick);
}
} // namespace

int HighestNeuralScore(const std::vector<float>& values,float& maximum) {
    int best=-1;
    for (unsigned i=0;i<values.size();++i) {
        if (values[i]>maximum) {
            maximum=values[i];
            best=int(i);
        }
    }
    return best;
}

namespace {
struct Pick {
    float score;
    bool below=false;
};

// All three networks replace a rejected score with -1 and retry, up to
// the output count. Training bypasses the cutoff and randomizes selection.
template<class Probe>
Pick Choose(CPlatoon& platoon,const CommandLine* args,const std::vector<float>& inputs,
            std::vector<float>& outputs,unsigned commander,int last,const char* cutoff,
            float initial,int& action,Probe probe) {
    auto& sim=*platoon.mSim;
    bool training=args && args->Find("/neuralnettraining");
    if (!training && platoon.mArmy->GetBrain()->mVictoryCondition=="demoralization" &&
        outputs.size()>commander && outputs[commander]>.5f) outputs[commander]=1.1f;

    float score=initial;
    for (unsigned attempt=0;attempt<outputs.size();++attempt) {
        score=-50.f;
        action=HighestNeuralScore(outputs,score);
        if (NeuralSetting<bool>(sim,"AI_NeuralUseRandom") || training) {
            if (outputs.size()>commander && outputs[commander]>-1.f && inputs.size()>14 && inputs[14]>0)
                action=int(commander);
            else {
                if (!sim.mRandom) throw std::logic_error("missing neural random stream");
                // 0x8e470f, 0x8ecaf6 and 0x8f5685 multiply by size - 1.
                action=int(sim.mRandom->mTwister.Integer(0,unsigned(outputs.size()-1)));
            }
            score=outputs[action];
        }
        if (action<0 || (NeuralSetting<float>(sim,cutoff)>score && !training)) {
            action=-1;
            return {score,true};
        }
        if (action>last) continue;
        if (probe(action)) return {score};
        outputs[action]=-1.f;
    }
    action=-1;
    return {score};
}

struct SurfaceLabel {
    const char* debug;
    const char* target;
};
SurfaceLabel SurfaceName(NeuralSurfaceAction action,bool naval) {
    using Action=NeuralSurfaceAction;
    switch (action) {
    case Action::LowestHealth: return {"Weakest","Weakest"};
    case Action::Nearest: return {"Closest","Closest"};
    case Action::HighestCost: return {"Highest Value","Highest"};
    case Action::RangedCost: return {"Highest Value Max Range","Highest (Range)"};
    case Action::Production: return {"Resource",naval?"Resource":"Structure"};
    case Action::RangedProduction: return {"Resource Max Range",naval?"Resource (Range)":"Structure (Range)"};
    case Action::Shield: return {"Shield","Shield"};
    case Action::RangedShield: return {"Shield Max Range","Shield (Range)"};
    case Action::Commander: return {"Commander","ACU"};
    case Action::Defense: return {"Defense","Defense"};
    case Action::RangedDefense: return {"Defense Max Range","Defense (Range)"};
    case Action::Mobile: return naval?SurfaceLabel{"Mobile Surface","Surface"}:SurfaceLabel{"Mobile","Mobile"};
    case Action::Engineer: return {"Engineer","Engineer"};
    case Action::AntiSurface: return {"AS Defense","AS"};
    case Action::RangedAntiSurface: return {"AS Defense Max Range","AS (Range)"};
    }
    throw std::out_of_range("invalid surface action name");
}

void AnnounceSurface(CPlatoon& platoon,bool naval,bool ranged,const char* name) {
    auto& sim=*platoon.mSim;
    auto* setting=naval?"AI_AnnounceNeuralNavalWeights":"AI_AnnounceNeuralWeights";
    if (NeuralSetting<bool>(sim,setting) || (platoon.mFlag130 && (!naval || ranged)))
        gpg::LOG_Printf("*AI DEBUG: PlatoonNeural%sAttack - %s -- Tick = %i",
                        naval?"Naval":"Land",name,sim.mTick);
}

void Describe(CPlatoon& platoon,const char* target,float score) {
    char description[256];
    if (target) std::snprintf(description,sizeof description,"Attacking %s %2.4f",target,double(score));
    else std::snprintf(description,sizeof description,"Running %2.4f",double(score));
    platoon.mText134=description;
}
} // namespace

float NeuralPlatoonDecision::Air(NeuralAirOrders& orders,CPlatoon& platoon,
        const gpg::Vector3& position,const std::vector<float>& inputs,
        std::vector<float> outputs,const CommandLine* args) {
    auto result=Choose(platoon,args,inputs,outputs,5,11,"AI_NeuralCutoffAir",0.f,mAction,[&](int i) {
        auto action=NeuralAirAction(i);
        if (action==NeuralAirAction::MobileAir &&
            platoon.mController->mType!=ESKIRMISHPLATOONTASK_NeuralAirAttack) return false;
        return orders.Acquire(platoon,action);
    });
    auto& sim=*platoon.mSim;
    if (mAction>=0) {
        auto& label=airActions[mAction];
        Announce(sim,label.debug);
        Describe(platoon,label.target,result.score);
        SIM_Log(sim,"Army %i: NeuralAirAttack: Attack%s\n",int(platoon.mArmy->mConstant.mIndex),label.log);
        orders.Issue(platoon,NeuralAirAction(mAction));
        return result.score;
    }
    if (result.below) {
        Announce(sim,"Move to Base - Below cutoff");
        Describe(platoon,nullptr,result.score);
    } else {
        Announce(sim,"Move to Base - loop fallout");
        platoon.mText134="Running (Fallout)";
    }
    NeuralAirRetreat(orders,platoon,position,mAttacked);
    return result.score;
}

float NeuralPlatoonDecision::Surface(NeuralSurfaceOrders& orders,CPlatoon& platoon,
        const gpg::Vector3& position,const std::vector<float>& inputs,
        std::vector<float> outputs,const CommandLine* args) {
    bool naval=orders.mNaval;
    auto* cutoff=naval?"AI_NeuralCutoffNaval":"AI_NeuralCutoff";
    auto result=Choose(platoon,args,inputs,outputs,8,14,cutoff,naval?0.f:-50.f,mAction,[&](int i) {
        auto action=NeuralSurfaceAction(i);
        return orders.Acquire(platoon,action) && (!orders.Ranged(action) || orders.InRange(platoon));
    });
    if (mAction>=0) {
        auto action=NeuralSurfaceAction(mAction);
        auto label=SurfaceName(action,naval);
        AnnounceSurface(platoon,naval,orders.Ranged(action),label.debug);
        Describe(platoon,label.target,result.score);
        orders.Issue(platoon,action);
        return result.score;
    }
    if (result.below) {
        AnnounceSurface(platoon,naval,false,"Move to Base - Below cutoff");
        Describe(platoon,nullptr,result.score);
    } else {
        AnnounceSurface(platoon,naval,false,"Move to Base - loop fallout");
        platoon.mText134=naval?"Running":"Running (Fallout)";
    }
    NeuralSurfaceRetreat(orders,platoon,position,mAttacked,mLandFlag74);
    return result.score;
}
} // namespace Moho
