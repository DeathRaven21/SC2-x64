#include "AiSkirmishResourceManager.h"
#include "AiResourceStorage.h"
#include "CAiBrain.h"
#include "EntityDB.h"
#include "NeuralDebug.h"
#include "RefDigest.h"
#include "SimArmy.h"
#include "Sim.h"
#include "Unit.h"
#include "gpg/Log.h"
#include "gpg/Str.h"
#include <cmath>

namespace Moho {
namespace {
constexpr auto Slush=ESKIRMISHRES_Slush;
constexpr auto All=ESKIRMISHRES_All;
using Manager=AiSkirmishResourceManager;
using Resource=EEconResource;
using Type=ESkirmishResourceType;

std::string Name(Type type) {
    SKIRMISH_RegisterEnums();
    return REF_GetLexical(gpg::REF_MakeDynamic(&type));
}

float SpendAll(AiResourceTypeManager& budget,float amount,float& fromSlush) {
    auto& slush=budget.mStored[Slush];
    if (slush>=amount) {
        slush-=amount;
        fromSlush=amount;
        return amount;
    }
    float paid=slush,remaining=amount-slush;
    fromSlush+=slush;
    slush=0.f;
    resource::Keys keys;
    for (auto& item:budget.mStored)
        if (item.first!=Slush) resource::Insert(keys,keys.size(),item.first);
    auto order=[&] { resource::Sort(keys,budget,int(keys.size())); };

    // Pass one apportions the post-slush remainder by the fraction of
    // each cap currently filled. Then sort again and draw largest-first.
    order();
    float initial=remaining;
    for (auto key:keys) {
        auto& funds=budget.mStored[key];
        auto cap=budget.mCaps[key];
        if (cap<=0.f) continue;
        float share=(funds/cap)*initial;
        if (share>remaining) share=remaining;
        if (funds>=share) {
            remaining-=share;
            funds-=share;
            paid+=share;
            fromSlush=paid;
        } else {
            remaining-=funds;
            paid+=funds;
            fromSlush+=funds;
            funds=0.f;
        }
        if (remaining<=0.f) return amount;
    }
    order();
    for (auto key:keys) {
        auto& funds=budget.mStored[key];
        if (funds>=remaining) {
            funds-=remaining;
            fromSlush=paid+remaining;
            return amount;
        }
        remaining-=funds;
        paid+=funds;
        fromSlush+=funds;
        funds=0.f;
    }
    return paid;
}
} // namespace

bool AiResourceTypeManager::MoreStored(Type a,Type b) const {
    auto get=[&](Type key) {
        auto found=mStored.find(key);
        return found==mStored.end() ? 0.f : found->second;
    };
    return get(a)>get(b);
}

AiSkirmishResourceManager::AiSkirmishResourceManager(Sim& sim) { Initialize(sim); }

void AiSkirmishResourceManager::Initialize(Sim& sim) {
    mSim=&sim;
    AddResource(ECON_ENERGY);
    AddResource(ECON_MASS);
    AddType(Slush,ECON_ENERGY,1.f,-1.f);
    AddType(Slush,ECON_MASS,1.f,-1.f);
    if (sim.mEntities) {
        auto& sets=sim.mEntities->mEntitySets;
        mFactories.Link().MoveToTailOf(&sets);
        mProducers.Link().MoveToTailOf(&sets);
    }
}

void Manager::AddResource(Resource r) {
    if (!mBudgets.count(r)) mBudgets.emplace(r,std::make_unique<AiResourceTypeManager>());
}

void Manager::AddType(Type storage,Resource r,float percent,float cap) {
    auto it=mBudgets.find(r);
    if (it==mBudgets.end() || !it->second->mStored.emplace(storage,0.f).second) return;
    SetPercent(storage,r,percent);
    SetCap(storage,r,cap);
}

void Manager::SetPercent(Type storage,Resource r,float percent) {
    auto& weights=mBudgets.at(r)->mPercent;
    weights[storage]=percent;
    float total=0.f,count=0.f;
    for (auto& [key,value]:weights) {
        if (key==Slush) continue;
        total+=value;
        count+=1.f;
    }
    if (total>1.f) {
        gpg::LOG_Printf("AI WARNING: Base created with too many weights for Resources - final value = %2.4f",total);
        const double reduction=(double(total)-1.)/double(count);
        gpg::LOG_Printf("AI WARNING: Reducing all weights by - %2.4f",reduction);
        for (auto& [key,value]:weights) {
            if (key==Slush) continue;
            value-=float(reduction);
            gpg::LOG_Printf("AI WARNING: %s new value = %2.4f",Name(key).c_str(),value);
        }
    }
    // This uses the original total even after weights have been reduced.
    weights[Slush]=1.f-total;
}

void Manager::AdjustPercent(Type storage,Resource r,float delta) {
    SetPercent(storage,r,mBudgets.at(r)->mPercent[storage]+delta);
}

void Manager::SetCap(Type storage,Resource r,float cap) {
    auto it=mBudgets.find(r);
    if (it==mBudgets.end()) return;
    auto& budget=*it->second;
    auto found=budget.mStored.find(storage);
    if (found==budget.mStored.end()) return;
    budget.mCaps[storage]=cap;
    if (cap>0.f && found->second>cap) {
        gpg::LOG_Printf("*AI DEBUG: (SetResourceCap) Over the cap - giving out funds");
        const float excess=found->second-cap;
        found->second=cap;
        budget.mStored[Slush]+=excess;
    }
}

void Manager::SetPercentFromCap(Type storage,Resource r,float delta) {
    // This sibling of AdjustPercent reads the cap but still calls 0x9539d0.
    SetPercent(storage,r,mBudgets.at(r)->mCaps[storage]+delta);
}

void Manager::Credit(float amount,Type storage,Resource r) {
    auto it=mBudgets.find(r);
    if (it==mBudgets.end()) return;
    auto found=it->second->mStored.find(storage);
    if (found!=it->second->mStored.end()) found->second+=amount;
}

void Manager::DebitSlush(float amount,Resource r) { Credit(-amount,Slush,r); }

void Manager::Distribute(float amount,Resource r) {
    auto it=mBudgets.find(r);
    if (it==mBudgets.end()) return;
    auto& budget=*it->second;
    auto& slush=budget.mStored[Slush];
    if (slush<0.f) {
        if (amount>std::fabs(slush)) {
            // 0x953f55 subtracts the signed (negative) slush balance.
            amount-=slush;
            slush=0.f;
        } else {
            slush+=amount;
            amount=0.f;
        }
    }
    float allocated=0.f;
    for (auto& [key,funds]:budget.mStored) {
        float share=budget.mPercent[key]*amount;
        funds+=share;
        allocated+=share;
        float cap=budget.mCaps[key];
        if (cap>0.f && funds>cap) {
            float excess=funds-cap;
            funds=cap;
            slush+=excess;
        }
    }
    if (allocated<amount || amount<allocated) slush+=amount-allocated;
}

float Manager::Spend(float amount,Type storage,Resource r) {
    float direct,slush;
    return Spend(amount,storage,r,direct,slush);
}

float Manager::Spend(float amount,Type storage,Resource r,float& direct,float& slush) {
    direct=slush=0.f;
    auto it=mBudgets.find(r);
    if (it==mBudgets.end()) return 0.f;
    auto& budget=*it->second;
    if (storage==All) return SpendAll(budget,amount,slush);
    auto found=budget.mStored.find(storage);
    if (found==budget.mStored.end()) return 0.f;
    auto& funds=found->second;
    if (amount<=funds) {
        direct=amount;
        funds-=amount;
        return amount;
    }
    direct=funds;
    float rest=amount-direct;
    funds=0.f;
    auto& available=budget.mStored[Slush];
    if (available-rest<0.f) {
        slush=available;
        available=0.f;
        return direct+slush;
    }
    slush=rest;
    available-=rest;
    return amount;
}

float Manager::Stored(Type storage,Resource r) const {
    auto it=mBudgets.find(r);
    if (it==mBudgets.end()) return 0.f;
    auto found=it->second->mStored.find(storage);
    return found==it->second->mStored.end() ? 0.f:found->second;
}

void Manager::Reconcile(float total,Resource r) {
    auto it=mBudgets.find(r);
    if (it==mBudgets.end()) return;
    float used=Available(All,r);
    for (auto& item:mReservations) {
        auto& v=item.second;
        used+=r==ECON_MASS ? v.mMass+v.mMassSlush:v.mEnergy+v.mEnergySlush;
    }
    it->second->mStored[Slush]+=total-used;
}

void Manager::FillCaps(Resource r) {
    auto it=mBudgets.find(r);
    if (it==mBudgets.end()) return;
    auto& b=*it->second;
    float needed=0.f;
    for (auto& [key,value]:b.mStored) {
        if (key!=Slush && b.mCaps[key]>=0.f) needed+=b.mCaps[key]-value;
    }
    if (needed>0.f && b.mStored[Slush]>needed) {
        for (auto& [key,value]:b.mStored) {
            if (key==Slush || b.mCaps[key]<0.f) continue;
            const float missing=b.mCaps[key]-value;
            if (missing>0.f) {
                value+=missing;
                b.mStored[Slush]-=missing;
            }
        }
    }
}

void Manager::Reserve(const Unit& unit,float mass,float energy,Type storage) {
    AiResourceReservation v{storage};
    Spend(mass,storage,ECON_MASS,v.mMass,v.mMassSlush);
    Spend(energy,storage,ECON_ENERGY,v.mEnergy,v.mEnergySlush);
    // A replacement pays first, then returns the previous reservation.
    Release(unit);
    mReservations[unit.GetId().value]=v;
}
void Manager::Release(const Unit& unit) { Release(unit.GetId()); }
void Manager::Release(EntId id) {
    auto it=mReservations.find(id.value);
    if (it==mReservations.end()) return;
    auto& v=it->second;
    if (v.mType!=All) Credit(v.mMass,v.mType,ECON_MASS);
    Credit(v.mMassSlush,Slush,ECON_MASS);
    if (v.mType!=All) Credit(v.mEnergy,v.mType,ECON_ENERGY);
    Credit(v.mEnergySlush,Slush,ECON_ENERGY);
    mReservations.erase(it);
}

float Manager::Reserved(const Unit& unit,Resource r) const {
    auto it=mReservations.find(unit.GetId().value);
    if (it==mReservations.end()) return 0.f;
    auto& v=it->second;
    return r==ECON_MASS ? v.mMass+v.mMassSlush:v.mEnergy+v.mEnergySlush;
}

void Manager::Prune() {
    auto* db=mSim ? mSim->mEntities:nullptr;
    if (!db) return;
    std::deque<EntId> expired;
    for (auto& item:mReservations) {
        auto* e=db->Find({item.first});
        if (!e || e->mVariable.mUnknown115) resource::Append(expired,{item.first});
    }
    while (!expired.empty()) {
        Release(expired.front());
        expired.pop_front();
    }
}

void Manager::PrintResourceData() const {
    gpg::LOG_Printf("*AI DEBUG: Base Totals - Mass Total = %6.2f - Energy Total = %6.2f",
                    Available(All,ECON_MASS),Available(All,ECON_ENERGY));
    for (auto r:{ECON_MASS,ECON_ENERGY}) {
        auto& b=*mBudgets.at(r);
        auto* label=r==ECON_MASS ? "MASS":"ENERGY";
        for (auto& [key,value]:b.mStored) {
            auto name=Name(key);
            gpg::LOG_Printf("*AI DEBUG: %s - %s percent = %1.4f",label,name.c_str(),b.mPercent.at(key));
            gpg::LOG_Printf("*AI DEBUG: %s - %s cap = %1.4f",label,name.c_str(),b.mCaps.at(key));
            gpg::LOG_Printf("*AI DEBUG: %s - %s stored = %4.2f",label,name.c_str(),value);
        }
    }
}

void Manager::DrawResourceData(const CAiBrain& brain) {                       // 0x955d60
    auto* sim=brain.mArmy ? brain.mArmy->GetSim():nullptr;
    if (!sim) return;
    auto& canvas=sim->PendingDraw();
    float y=100.f;
    auto line=[&](const std::string& text) {
        draw::AddScreenText(canvas,{10.f,y},text.c_str(),12,0xffffffff);
        y+=12.f;
    };
    // The original CRT rounds exact decimal ties away from zero.
    auto two=[](float v) { return std::round(double(v)*100.)/100.; };
    line("********Econ Totals********");
    line(gpg::STR_Printf("Mass Total: %6.2f",two(Available(All,ECON_MASS))));
    line(gpg::STR_Printf("Energy Total: %6.2f",two(Available(All,ECON_ENERGY))));
    line(gpg::STR_Printf("Mass Reservation Total: %6.2f",two(Reserved(ECON_MASS))));
    line(gpg::STR_Printf("Energy Reservation Total: %6.2f",two(Reserved(ECON_ENERGY))));
    for (auto r:{ECON_MASS,ECON_ENERGY}) {
        auto* label=r==ECON_MASS ? "Mass":"Energy";
        line(gpg::STR_Printf("********%s********",label));
        auto& budget=*mBudgets.at(r);
        for (auto& [key,value]:budget.mStored) {
            const auto name=Name(key);
            auto percent=std::round(double(budget.mPercent[key])*100.);
            auto cap=std::round(double(budget.mCaps[key])*10000.)/10000.;
            line(gpg::STR_Printf("%s - %s percent: %2.0f%%",label,name.c_str(),percent));
            line(gpg::STR_Printf("%s - %s cap: %1.4f",label,name.c_str(),cap));
            line(gpg::STR_Printf("%s - %s stored: %4.2f",label,name.c_str(),two(value)));
        }
    }
}

float Manager::Available(Type storage,Resource r) const {
    auto it=mBudgets.find(r);
    if (it==mBudgets.end()) return 0.f;
    auto& balances=it->second->mStored;
    if (storage==All) {
        float sum=0.f;
        for (auto& entry:balances) sum+=entry.second;
        return sum;
    }
    auto bucket=balances.find(storage);
    if (bucket==balances.end()) return 0.f;
    if (storage==Slush) return bucket->second;
    return bucket->second+Stored(Slush,r);
}

float Manager::Reserved(Resource r) const {
    float total=0.f;
    for (auto& [id,v]:mReservations) {
        if (r==ECON_MASS) total=(v.mMass+total)+v.mMassSlush;
        else total=(v.mEnergy+total)+v.mEnergySlush;
    }
    return total;
}
} // namespace Moho
