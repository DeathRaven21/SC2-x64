#include "SimEconomy.h"
#include "Sim.h"
#include "SimArmy.h"
#include "ArmyStats.h"
#include <cstdint>
#include <stdexcept>

namespace Moho {
namespace {
CArmyStats& OwnerStats(const CEconomy& economy) {
    auto* sim=economy.mSim;
    auto* army=sim && economy.mArmyIndex<sim->mArmies.size() ? sim->mArmies[economy.mArmyIndex] : nullptr;
    auto* stats=army ? army->GetStats() : nullptr;
    if (!stats) throw std::logic_error("economy has no army stats");
    return *stats;
}

void Add(SEconValue& dest,const SEconValue& v) {
    dest.mEnergy+=v.mEnergy;
    dest.mMass=v.mMass+dest.mMass;
    dest.mResearch=v.mResearch+dest.mResearch;
}
}

CEconStorage::CEconStorage(CEconomy& owner,SEconValue v) : mOwner(&owner),mValue(v) {
    Adjust(1);
}
CEconStorage::~CEconStorage() {
    if (mOwner) Adjust(-1);
}
void CEconStorage::Set(SEconValue amount) {
    Adjust(-1);
    mValue=amount;
    Adjust(1);
}
void CEconStorage::Adjust(int sign) {
    for (int i=0;i<3;++i) {
        auto amount=CEconomy::StorageAmount(mValue[i]);
        mOwner->mTotals.mTotals[i]+=amount*static_cast<unsigned long long>(sign);
    }
}

CEconomy::CEconomy(Sim* sim,unsigned index,SEconValue stored)
    : mSim(sim),mArmyIndex(index),mStorage(std::make_unique<CEconStorage>(*this,SEconValue{})) {
    mStorage->Set({1e9f,1e9f,1e9f});                                          // 0x1526c3c
    mTotals.mValues[0]=stored;
}

unsigned long long CEconomy::StorageAmount(float value) {
    // The original CRT conversion truncates toward zero. Its x87 FISTP
    // returns the integer indefinite on overflow or unordered input.
    auto n=value>=-0x1p63f && value<0x1p63f ? std::int64_t(value) : INT64_MIN;
    return static_cast<unsigned long long>(n);
}

void CEconomy::SetStorage(SEconValue amount) {
    if (!mStorage) throw std::logic_error("economy has no storage");
    mStorage->Set(amount);
}
void CEconomy::SetMaxStorage(EEconResource resource,unsigned long long n) {
    if (unsigned(resource)<3) mTotals.mTotals[resource]=n;
}

void CEconomy::Give(SEconValue amount,bool alsoRecord) {
    Add(mGiven,amount);
    if (alsoRecord) Add(mRecorded,amount);
}
void CEconomy::AddValue50(SEconValue amount) { Add(mTotals.mValues[2],amount); }

void CEconomy::Refund(SEconValue amount,bool built) {
    for (int i=0;i<3;++i) mTotals.mValues[0][i]=amount[i]+mTotals.mValues[0][i];
    auto& stats=OwnerStats(*this);
    stats.Add("Economy_TotalConsumed_Mass",-amount.mMass);
    stats.Add("Economy_TotalConsumed_Energy",-amount.mEnergy);
    if (built) {
        stats.Add("Units_MassValue_Built",-amount.mMass);
        stats.Add("Units_EnergyValue_Built",-amount.mEnergy);
    }
}

SEconValue CEconomy::Take(SEconValue amount) {
    auto& stored=mTotals.mValues[0];
    SEconValue taken;
    for (int i=0;i<3;++i) {
        taken[i]=stored[i]>amount[i] ? amount[i] : stored[i];
        float remainder=stored[i]-taken[i];
        stored[i]=remainder>0.f ? remainder : 0.f;
    }
    auto& stats=OwnerStats(*this);
    stats.Add("Economy_TotalConsumed_Mass",taken.mMass);
    stats.Add("Economy_TotalConsumed_Energy",taken.mEnergy);
    return taken;
}
} // namespace Moho
