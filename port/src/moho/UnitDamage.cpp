#include "Unit.h"
#include "UnitBlueprint.h"
#include "AiSkirmishStrategicManager.h"
#include "CAiBrain.h"
#include "CommandTaskActions.h"
#include "SimArmy.h"
#include "GridLine.h"
#include "../gpg/FloatMath.h"
#include <algorithm>
#include <cstdint>

namespace Moho {
TrackedDamage::TrackedDamage(Unit* source,float amount,int tick)
    : mSource(source),mAmount(gpg::LoadX87(amount)),mTick(tick) {}

namespace {
bool Expired(const TrackedDamage& record,int tick,int decay) {
    auto* unit=record.mSource.Get();
    return !unit || unit->IsDead() || int(unsigned(tick)-unsigned(record.mTick))>decay;
}

int TruncateAward(long double value) {
    // FISTP qword with truncation, followed by a read of the low word.
    // The integer indefinite for invalid input has a zero low word.
    if (!(value>=-0x1p63L && value<0x1p63L)) return 0;
    return int(std::int64_t(value));
}

float Multiplier(Unit& source) {
    return source.GetAttributes().mValues[26];
}
}

void Unit::TakeDamage(Entity* instigator,float amount,const char* reason) {
    if (IsDead()) return;
    ScopedWeakPtr<Unit> alive(this);
    ScopedWeakPtr<Entity> from(instigator);
    float before=mVariable.mUnknown1C[0];
    float scaled=GetAttributes().mValues[25]*amount;
    AdjustHealth(instigator,gpg::LoadX87(-scaled));
    if (!alive.Get()) return;
    float remaining=mVariable.mUnknown1C[0];
    if (auto* source=from.Get()?from.Get()->AsUnit():nullptr) {
        // The credit is capped by health before the hit, even when a
        // protection flag blocked the health change.
        RecordDamage(source,gpg::LoadX87(before>scaled?scaled:before));
        if (auto* brain=mArmy?mArmy->GetBrain():nullptr) {
            if (auto* strategy=brain->GetStrategicManager()) strategy->EnemyDamageTaken(*source);
        }
    }
    if (remaining<=0 && alive.Get()) {
        float maximum=mVariable.mUnknown1C[1];
        float ratio=remaining<0 && maximum>0?-(remaining/maximum):0.f;
        RequireCommandActions(mSim).Kill(*this,from.Get(),reason,ratio);
    }
}

void Unit::RecordDamage(Unit* source,float amount) {
    const auto& bp=GetUnitBlueprint()->mGeneral;
    if (bp.mExperienceType!=RULEUET_ByContribution && bp.mExperienceType!=RULEUET_ByDistance) return;
    int tick=mSim->mTick;
    bool found=false;
    auto& log=mTrackedDamage;
    log.erase(std::remove_if(log.begin(),log.end(),[&](const auto& entry) {
        // Refresh before pruning. Even a record about to be erased suppresses insertion.
        if (entry->mSource.Get()==source) {
            entry->mAmount+=amount;
            entry->mTick=tick;
            found=true;
        }
        return Expired(*entry,tick,bp.mTrackedDamageDecayThreshold);
    }),log.end());
    if (!found) log.push_back(std::make_unique<TrackedDamage>(source,amount,tick));
}

void Unit::DistributeExperience(Entity* instigator) {
    const auto& bp=GetUnitBlueprint()->mGeneral;
    unsigned xp=bp.mExperienceValue;
    if (!xp) return;
    if (bp.mExperienceType==RULEUET_Direct) {
        if (auto* source=instigator?instigator->AsUnit():nullptr)
            source->AwardExperience(TruncateAward(static_cast<long double>(xp)*Multiplier(*source)));
        return;
    }
    bool weighted=bp.mExperienceType==RULEUET_ByContribution;
    if (!weighted && (bp.mExperienceType!=RULEUET_ByDistance || !instigator)) return;

    auto& log=mTrackedDamage;
    int tick=mSim->mTick;
    float total=0;
    float radius=bp.mExperienceDistanceThreshold;
    log.erase(std::remove_if(log.begin(),log.end(),[&](const auto& entry) {
        if (Expired(*entry,tick,bp.mTrackedDamageDecayThreshold)) return true;
        auto& source=*entry->mSource.Get();
        if (weighted) {
            if (!source.GetUnitBlueprint()->mGeneral.mEarnXPFromCombat) return true;
            total=entry->mAmount+total;
            return false;
        }
        // The radius follows the killing entity, even for a non-unit instigator.
        const auto& p=source.GetPosition();
        const auto& q=instigator->mVariable.mTransform28.position;
        float x=p.x-q.x,y=p.y-q.y,z=p.z-q.z;
        return y*y+z*z+x*x>radius*radius;
    }),log.end());
    if (log.empty()) return;
    if (!weighted) {
        float share=float(static_cast<long double>(xp)/log.size());
        for (auto& record:log) {
            if (auto* source=record->mSource.Get())
                source->AwardExperience(TruncateAward(static_cast<long double>(share)*Multiplier(*source)));
        }
        return;
    }
    float reciprocal=1.f/total,carry=0;
    for (auto& record:log) {
        if (auto* source=record->mSource.Get()) {
            float value=record->mAmount*reciprocal*Multiplier(*source)*float(xp)+carry;
            int award=RoundToInt(value);
            carry=value-float(award);
            source->AwardExperience(award);
        }
    }
}
} // namespace Moho
