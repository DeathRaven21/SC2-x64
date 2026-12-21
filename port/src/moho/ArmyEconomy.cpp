#include "SimEconomy.h"
#include "ArmyStats.h"
#include "CAiBrain.h"
#include "CommandCosts.h"
#include "Sim.h"
#include "SimArmy.h"
#include "UnitEconomy.h"
#include "gpg/fastvector.h"
#include <stdexcept>

namespace Moho {
namespace {
void Add(SEconValue& dest,const SEconValue& value) {
    for (int i=0;i<3;++i) dest[i]=value[i]+dest[i];
}
SEconValue Subtract(const SEconValue& a,const SEconValue& b) {
    SEconValue result;
    for (int i=0;i<3;++i) {
        auto difference=a[i]-b[i];
        result[i]=difference>0 ? difference : 0.f;
    }
    return result;
}
SEconValue Scaled(SEconValue v,float factor) {
    for (int i=0;i<3;++i) v[i]*=factor;
    return v;
}
int CountResources(const SEconValue& v) {
    return (v.mEnergy!=0)+(v.mMass!=0)+(v.mResearch!=0);
}

SEconValue Share(const std::vector<SimArmy*>& allies,SEconValue& excess) {
    gpg::fastvector_n<CEconomy*,2> receivers;
    for (auto* ally:allies) {
        if (!ally) continue;
        auto* target=ally->GetEconomy();
        if (!target) continue;
        for (int i=0;i<3;++i) {
            if (target->mTotals.Total(EEconResource(i))>target->mTotals.mValues[0][i]) {
                // The army is queried again when appending to the receiver list.
                auto* recipient=ally->GetEconomy();
                if (recipient) receivers.InsertRange(receivers.end(),&recipient,&recipient+1);
                break;
            }
        }
    }
    SEconValue shared;
    if (!CountResources(excess)) return shared;
    auto remaining=receivers.size();
    for (auto* target:receivers) {
        auto share=Scaled(excess,1.f/float(remaining--));
        for (int i=0;i<3;++i) {
            // 0x8a3d54 subtracts in x87 before the store to float. Once an
            // army qualifies, even a negative capacity for a different
            // resource participates in this minimum.
            auto free=float(target->mTotals.Total(EEconResource(i))-target->mTotals.mValues[0][i]);
            if (!(free>share[i])) share[i]=free;
        }
        Add(target->mGiven,share);
        Add(target->mRecorded,share);
        excess=Subtract(excess,share);
        Add(shared,share);
    }
    return shared;
}

void Publish(CArmyStats& stats,const CEconomy& economy,const SEconValue& spent,
             const SEconValue& shared,const SEconValue& excess) {
    auto& income=economy.mGiven;
    auto& totals=economy.mTotals.mValues;
    auto cap=economy.StorageLimits();
    stats.Add("Economy_TotalProduced_Mass",income.mMass);
    stats.Add("Economy_TotalProduced_Energy",income.mEnergy);
    stats.Add("Economy_TotalConsumed_Mass",spent.mMass);
    stats.Add("Economy_TotalConsumed_Energy",spent.mEnergy);
    stats.Set("Economy_Income_Mass",income.mMass);
    stats.Set("Economy_Income_Energy",income.mEnergy);
    stats.Set("Economy_Output_Mass",spent.mMass);
    stats.Set("Economy_Output_Energy",spent.mEnergy);
    stats.Set("Economy_Stored_Mass",totals[0].mMass);
    stats.Set("Economy_Stored_Energy",totals[0].mEnergy);
    stats.Set("Economy_MaxStorage_Mass",cap.mMass);
    stats.Set("Economy_MaxStorage_Energy",cap.mEnergy);
    stats.Set("Economy_Reclaimed_Mass",totals[2].mMass);
    stats.Set("Economy_Reclaimed_Energy",totals[2].mEnergy);
    stats.Add("Economy_Shared_Mass",shared.mMass);
    stats.Add("Economy_Shared_Energy",shared.mEnergy);
    stats.Set("Economy_Trend_Mass",(economy.mRecorded.mMass-totals[3].mMass)*10.f);
    stats.Set("Economy_Trend_Energy",(economy.mRecorded.mEnergy-totals[3].mEnergy)*10.f);
    stats.Set("Economy_Ratio_Mass",cap.mMass>0 ? totals[0].mMass/cap.mMass : 0.f);
    stats.Set("Economy_Ratio_Energy",cap.mEnergy>0 ? totals[0].mEnergy/cap.mEnergy : 0.f);
    stats.SetGreaterOf("Economy_PeakStorage_Mass",cap.mMass);
    stats.SetGreaterOf("Economy_PeakStorage_Energy",cap.mEnergy);
    stats.Add("Economy_AccumExcess_Energy",excess.mEnergy);
    stats.Add("Economy_AccumExcess_Mass",excess.mMass);
    stats.Add("Economy_TotalProduced_Research",income.mResearch);
    stats.Set("Economy_Income_Research",income.mResearch);
}
} // namespace

std::vector<SimArmy*> SimArmy::GetAllies() const {
    std::vector<SimArmy*> result;
    auto& members=mVariable.mSets[ALLIANCE_Ally];
    auto* sim=GetSim();
    for (auto i=members.GetNext(~0u);i!=members.Max();i=members.GetNext(i)) {
        if (i!=mConstant.mIndex)
            result.push_back(sim && i<sim->mArmies.size() ? sim->mArmies[i] : nullptr);
    }
    return result;
}

SEconValue CEconomy::StorageLimits() const {
    return {float(mTotals.Total(ECON_ENERGY)),float(mTotals.Total(ECON_MASS)),
            float(mTotals.Total(ECON_RESEARCH))};
}

void CEconomy::Update() {
    auto* owner=mSim && mArmyIndex<mSim->mArmies.size() ? mSim->mArmies[mArmyIndex] : nullptr;
    if (!owner) throw std::logic_error("economy update needs an army");
    SEconValue single,mixed;
    for (auto* n=mRequests.mNext;n!=&mRequests;n=n->mNext) {
        auto* request=static_cast<CEconRequest*>(n);
        auto need=Subtract(request->mRequested,request->mAvailable);
        Add(CountResources(need)>1 ? mixed : single,need);
    }
    auto income=mGiven;
    auto& bonus=owner->mVariable.mValues17C;
    if (bonus[0]!=0 && bonus[1]!=0) income=Scaled(income,bonus[1]+1.f);
    auto available=mTotals.mValues[0];
    Add(available,income);
    auto demand=single;
    Add(demand,mixed);

    // Find the tightest resource first. Then apply the remainder, after
    // reserving the mixed requests, to demand outside that resource.
    int limiting=0;
    float ratio=1.f;
    for (int i=0;i<3;++i) {
        if (demand[i]*ratio>available[i]) {
            ratio=available[i]/demand[i];
            limiting=i;
        }
    }
    auto spare=Subtract(available,Scaled(mixed,ratio));
    float other=1.f;
    for (int i=0;i<3;++i)
        if (i!=limiting && single[i]*other>spare[i]) other=spare[i]/single[i];

    SEconValue spent;
    for (auto* n=mRequests.mNext;n!=&mRequests;n=n->mNext) {
        auto* request=static_cast<CEconRequest*>(n);
        auto need=Subtract(request->mRequested,request->mAvailable);
        auto amount=Scaled(need,need[limiting]!=0 ? ratio : other);
        Add(spent,amount);
        available=Subtract(available,amount);
        Add(request->mAvailable,amount);
    }

    // The per-class accounting uses the two aggregate products, even when
    // the sum granted in list order differs from that estimate.
    mTotals.mValues[3]=demand;
    mTotals.mValues[4]=Scaled(mixed,ratio);
    Add(mTotals.mValues[4],Scaled(single,other));
    mTotals.mValues[1]=mGiven;
    auto allies=owner->GetAllies();
    auto capacity=StorageLimits();
    SEconValue excess;
    for (int i=0;i<3;++i)
        if (available[i]>capacity[i]) excess[i]=available[i]-capacity[i];
    auto shared=mSharing ? Share(allies,excess) : SEconValue{};
    for (int i=0;i<3;++i) {
        float value=capacity[i]>available[i] ? available[i] : capacity[i];
        mTotals.mValues[0][i]=value<0 ? 0.f : value;
    }

    if (auto* brain=owner->GetBrain();brain && brain->mCommandSpending)
        owner->GetBrain()->mCommandSpending->RecordIncome(income);
    auto* stats=owner->GetStats();
    if (!stats) throw std::logic_error("economy update needs army statistics");
    Publish(*stats,*this,spent,shared,excess);
    mGiven={};
    mRecorded={};
}
} // namespace Moho
