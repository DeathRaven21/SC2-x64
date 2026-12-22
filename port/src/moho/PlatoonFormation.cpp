#include "Platoon.h"
#include "AiSkirmishBase.h"
#include "BoundsTree.h"
#include "GameRules.h"
#include "GameSort.h"
#include "PlatoonBlueprint.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include <cmath>
#include <stdexcept>

namespace Moho {
namespace {
RRuleGameRules& Rules(const CPlatoon& pool) {
    if (!pool.mSim || !pool.mSim->mRules) throw std::logic_error("missing platoon rules");
    return *pool.mSim->mRules;
}

template<class Accept>
void Candidates(const CPlatoon& pool,const RSquadMakeup& squad,
                const gpg::Vector3& center,float radius,bool squared,Accept accept) {
    auto category=Rules(pool).ParseCategory(squad.mCategory.c_str());
    UnitSet units;
    pool.Select(SQUADCLASS_Unassigned,category,1000,units);
    for (auto* member:units.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (!unit || unit->IsDead() || unit->IsDestroyed() || unit->IsBeingBuilt() || unit->HasState(14))
            continue;
        const auto& position=unit->GetPosition();
        float dx=position.x-center.x,dz=position.z-center.z;
        float distance=dx*dx+dz*dz;
        // Eligibility takes a square root. The actual transfer squares the
        // original radius. Exact base identity bypasses either distance test.
        bool near=squared ? radius*radius>distance:double(radius)>std::sqrt(double(distance));
        auto* base=unit->mSkirmishBase;
        if (near || (base && !draw::CompareVectorBytes(base->mPosition,center))) accept(*unit,distance);
    }
}

struct Candidate { Unit* unit; float distance; };
} // namespace

bool CPlatoon::CanForm(const char* name,const gpg::Vector3& center,float radius) const { // 0x841770
    auto* bp=Rules(*this).FindPlatoon(RResId(name));
    if (!bp) return false;
    int total=0;
    for (const auto& squad:bp->mGlobalSquads) {
        int count=0;
        Candidates(*this,squad,center,radius,false,[&](Unit&,float) { ++count; });
        if (count<squad.mUnitMin) return false;
        total+=count;
    }
    return total!=0;
}

void CPlatoon::FormInto(CPlatoon& dst,const char* name,const gpg::Vector3& center,float radius) { // 0x841b60
    auto* bp=Rules(*this).FindPlatoon(RResId(name));
    if (!bp) return;
    for (const auto& spec:bp->mGlobalSquads) {
        auto* type=gpg::RTYPE_Of<ESquadClass>();
        auto* values=type ? static_cast<const gpg::REnumType*>(type->IsEnumType()):nullptr;
        int token=0;
        if (!values || !values->GetEnumValue(spec.mSquad.c_str(),&token))
            throw std::logic_error("invalid platoon squad class");
        auto role=ESquadClass(token);
        // The original uses an eight-byte candidate vector. Its insertion
        // helpers copy both fields and support a source inside the same vector.
        std::vector<Candidate> candidates;                                    // 0x849610, 0x849d20
        Candidates(*this,spec,center,radius,true,[&](Unit& unit,float distance) {
            candidates.push_back({&unit,distance});
        });
        GameSort(candidates.begin(),candidates.end(),int(candidates.size()),[](auto a,auto b) {
            return a.distance<b.distance;
        });
        UnitSet picked;
        int count=0;
        for (auto entry:candidates) {
            picked.Insert(entry.unit);
            if (++count==spec.mUnitMax) break;
        }
        // Subsequent categories see what remains in the source pool.
        if (!mArmy) throw std::logic_error("platoon has no army");
        mArmy->RemoveFromPlatoon(picked);
        auto* squad=dst.GetSquad(role);
        if (!squad) squad=&dst.AddSquad(role,spec.mFormationName.c_str());
        squad->Add(dst,picked);
    }
}
} // namespace Moho
