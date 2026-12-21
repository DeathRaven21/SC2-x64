#include "PlatoonNeuralInputs.h"
#include "AiAttacker.h"
#include "AiBrainSkirmishState.h"
#include "CAiBrain.h"
#include "NeuralNetwork.h"
#include "PlatoonNeuralSettings.h"
#include "PlatoonSurfaceOrders.h"
#include "EntityScript.h"
#include "GameRules.h"
#include "InfluenceMap.h"
#include "Platoon.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitWeapon.h"
#include "WeaponBlueprint.h"
#include <cstdlib>
#include <stdexcept>

namespace Moho {
void NeuralForceStats(std::vector<float>& stats,const CPlatoon& platoon,
                      unsigned primary,unsigned secondary,float scale,UnitSet units) {
    stats.assign(15,0.f);
    auto exclude=platoon.mSim->mRules->ParseCategory("SILO STRUCTURE, STRUCTURE ARTILLERY SIZE16");
    for (auto* entry:units.mMembers) {
        auto* unit=static_cast<Unit*>(entry);
        float progress=unit->mVariable.mUnknown64;
        if (unit->IsDead() || unit->mVariable.mUnknown1C[0]<=0.f ||
            (unit->HasState(14) && !unit->HasCategory("UPGRADEMODULE"))) continue;
        if (unit->HasCategory("COMMAND")) stats[14]+=1.f;
        stats[0]+=progress*scale;
        stats[1]+=unit->mVariable.mUnknown1C[0]*scale;
        auto* bp=unit->GetUnitBlueprint();
        if (!exclude.mSet.Contains(unsigned(bp->mBlueprintOrdinal))) {
            auto* attacker=unit->mAttacker;
            for (unsigned i=0;attacker && i<attacker->WeaponCount();++i) {
                auto* weapon=attacker->WeaponAt(i);
                const auto& attr=weapon->mAttributes;
                float damage=attr.mDamage*attr.mRateOfFire;
                if (auto n=weapon->mBlueprint->mProjectilesPerOnFire;n>0) damage=float(n)*damage;
                if (!weapon->mEnabled) continue;
                damage=damage*progress*scale;
                if (weapon->mFlags7C & primary) {
                    stats[2]+=damage;
                    unsigned index=unit->HasUnitMotion()?6:9;
                    if (attr.mMaxRadius>25.f) index+=attr.mMaxRadius>45.f?2:1;
                    stats[index]+=damage;
                } else if (weapon->mFlags7C & secondary) {
                    stats[12]+=damage;
                }
            }
        }
        // The speed slot starts at zero and only stores a smaller speed.
        if (stats[3]>bp->mPhysics.mMaxSpeed && progress==1.f) stats[3]=bp->mPhysics.mMaxSpeed;
        stats[4]+=(bp->mEconomy.mMassValue+bp->mEconomy.mEnergyValue)*scale;
        if (TestEntityMethod(*unit,"ShieldIsOn")) stats[5]+=GetShieldHealth(*unit)*scale;
        const auto& rates=unit->GetAttributes().mValues;
        stats[13]+=(rates[14]+(rates[16]-1.f))*progress*scale;
    }
}

void NeuralCombatInputs(std::vector<float>& input,std::vector<float>& own,
                        const CPlatoon& platoon,ELayer layer,const gpg::Vector3& center,
                        float radius,const std::vector<float>& other,const UnitSet& units) {
    input.clear();
    NeuralForceStats(own,platoon,layer,0,1.f,units);
    const auto& map=*platoon.mArmy->GetInfluenceMap();
    int ring=int(radius*2.f/float(map.mCellSize));
    auto append=[&](EThreatType type) {
        own.push_back(float(std::abs(int(map.ThreatAt(center,ring,false,type,ALLIANCE_Enemy)))));
    };
    append(layer==LAYER_Air?THREATTYPE_StructureAntiAir:THREATTYPE_StructureAntiSurface);
    append(layer==LAYER_Air?THREATTYPE_AntiAir:THREATTYPE_AntiSurface);

    if (other.size()<own.size()) throw std::invalid_argument("missing opposing platoon scores");
    input.reserve(2*own.size());
    // Each side gets a separate pass, so both halves have the same slot order.
    for (auto* side:{static_cast<const std::vector<float>*>(&own),&other}) {
        for (std::size_t i=0;i<own.size();++i) {
            float maximum=own[i]>other[i]?own[i]:other[i];
            input.push_back(own[i]==0.f && other[i]==0.f?0.f:(*side)[i]/maximum);
        }
    }
}

void NeuralThreatPoint(std::vector<gpg::Vector3>& points,const CPlatoon& platoon,
                       const gpg::Vector3& center,float radius) {
    auto* map=platoon.mArmy->GetInfluenceMap();
    points.clear();
    auto hit=map->HighestEnemyThreat(center,radius);
    points.push_back(hit.mThreat>0?hit.mPosition:gpg::Vector3{0.f,0.f,0.f});
}

namespace {
// 0x8e9430, 0x8e94a0. Each candidate owns a snapshot of the units in range.
struct NeuralCandidate {
    gpg::Vector3 point;
    std::vector<float> inputs,outputs,stats;
    UnitSet targets;
};

unsigned RunNetwork(CAiBrain& owner,const std::string& name,NeuralCandidate& candidate,int outputs) {
    auto* net=owner.FindNeuralNetwork(name);
    std::unique_ptr<NeuralNetwork> previous;
    int n=int(candidate.inputs.size()),hidden=2*(n+outputs);
    if (!net) {
        net=&owner.AddNeuralNetwork(name,n,hidden,outputs);
        net->LoadWeights();
    } else if (net->mInput.mNodes!=n || net->mHidden.mNodes!=hidden ||
               net->mHidden.mChildNodes!=outputs) {
        // 0x8e89a8, 0x8f201e, 0x8f9e68 replace the map entry but evaluate
        // the old network for this frame. Retain it through the output copy.
        previous=std::move(owner.mSkirmish->mNetworks.at(name));
        owner.RemoveNeuralNetwork(name);
        owner.AddNeuralNetwork(name,n,hidden,outputs);
    }
    for (int i=0;i<n;++i) net->SetInput(i,candidate.inputs[i]);
    net->FeedForward();
    candidate.outputs=net->Outputs();
    return net->mTrainingCount;
}

template<class Orders>
unsigned EvaluateTargets(NeuralAttackData& data,CPlatoon& p,Orders& orders,
                         const gpg::Vector3& position,ELayer layer,unsigned mode,
                         float scale,const std::string& network) {
    auto& brain=*p.mArmy->GetBrain();
    auto friends=brain.GetUnitsAroundPoint(orders.mAll,position,orders.mSearchRadius,ALLIANCE_Ally);
    auto members=p.Units();
    for (auto* e:members.mMembers) friends.Insert(static_cast<Unit*>(e));
    bool air=layer==LAYER_Air;
    NeuralForceStats(data.mFriendly,p,mode,air && mode!=16?16:0,
                     scale>0.f?scale:orders.mAggressiveness,friends);
    auto& map=*p.mArmy->GetInfluenceMap();
    int ring=int(orders.mRadius/float(map.mCellSize));
    for (auto type:{air?THREATTYPE_StructureAntiAir:THREATTYPE_StructureAntiSurface,
                   air?THREATTYPE_AntiAir:THREATTYPE_AntiSurface})
        data.mFriendly.push_back(float(std::abs(int(map.ThreatAt(position,ring,false,type,ALLIANCE_Ally)))));

    // 0x8e845d, 0x8f1b26, 0x8f997f obtain a second brain for network storage.
    // Recon and threat queries still belong to the platoon's own army.
    auto& armies=p.mSim->mArmies;
    auto* owner=armies.empty() || !armies[0]?nullptr:armies[0]->GetBrain();
    if (!owner) throw std::logic_error("neural attack requires the first army's brain");
    std::vector<gpg::Vector3> points;
    NeuralThreatPoint(points,p,position,orders.mRadius);
    std::vector<NeuralCandidate> choices;
    unsigned trainingCount=0;
    for (const auto& point:points) {
        NeuralCandidate item;
        item.point=point;
        item.targets=brain.GetUnitsAroundPoint(orders.mAll,point,orders.mSearchRadius,ALLIANCE_Enemy);
        NeuralCombatInputs(item.inputs,item.stats,p,layer,point,orders.mSearchRadius,data.mFriendly,item.targets);
        trainingCount=RunNetwork(*owner,network,item,air?12:15);
        choices.push_back(item);
    }
    // NeuralThreatPoint supplies a zero point when the map is empty.
    auto* selected=&choices.front();
    float best=-1.f;
    for (auto& item:choices) {
        if (layer==LAYER_Land) {
            float sum=0;
            for (float f:item.outputs) sum+=f;
            if (best<0 || sum>best) { best=sum;selected=&item; }
        } else {
            float dx=position.x-item.point.x,dz=position.z-item.point.z;
            float d=dz*dz+dx*dx;
            if (best<0 || best>d) { best=d;selected=&item; }
        }
    }
    data.mOutputs=selected->outputs;
    data.mInputs=selected->inputs;
    data.mHostile=selected->stats;
    orders.mOrigin=selected->point;
    orders.mUnits=selected->targets;
    return trainingCount;
}
} // namespace

unsigned NeuralAttackData::Evaluate(CPlatoon& p,NeuralAirOrders& orders,const gpg::Vector3& position) {
    float scale=NeuralSetting<float>(*p.mSim,"AI_NeuralFriendMultAir");
    return EvaluateTargets(*this,p,orders,position,LAYER_Air,orders.mMode,scale,orders.mName);
}

unsigned NeuralAttackData::Evaluate(CPlatoon& p,NeuralSurfaceOrders& orders,const gpg::Vector3& position) {
    auto layer=orders.mNaval?LAYER_Water:LAYER_Land;
    float scale=NeuralSetting<float>(*p.mSim,orders.mNaval?"AI_NeuralFriendMultNaval":"AI_NeuralFriendMult");
    return EvaluateTargets(*this,p,orders,position,layer,layer,scale,orders.mNaval?"NavalAttack":"LandAttack");
}
} // namespace Moho
