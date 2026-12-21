#include "PlatoonCarriers.h"
#include "AiTransport.h"
#include "GameRules.h"
#include "GameSort.h"
#include "PlatoonTeleport.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
bool CarrierDistance::operator()(const Unit* first,const Unit* second) const {
    auto distance=[&](const Unit* unit) {
        auto& p=unit->GetPosition();
        float dx=p.x-point.x,dz=p.z-point.z;
        return dz*dz+dx*dx;
    };
    return distance(first)<distance(second);
}

void SortCarriers(std::vector<Unit*>& carriers,int budget,gpg::Vector3 point) {
    GameSort(carriers.begin(),carriers.end(),budget,CarrierDistance{point});
}

bool SelectCarriers(SimArmy& army,UnitSet& out,int slots,int experimentals,gpg::Vector3 point) {
    auto* pool=army.FindPlatoon("ArmyPool");
    if (!pool) return false;
    auto& rules=*army.GetSim()->mRules;
    auto normal=rules.ParseCategory("TRANSPORTATION -EXPERIMENTAL");
    auto heavy=rules.ParseCategory("TRANSPORTATION EXPERIMENTAL");
    auto sorted=[&](const EntityCategory& category) {
        UnitSet members;
        pool->Select(SQUADCLASS_Unassigned,category,1000,members);
        std::vector<Unit*> values;
        values.reserve(members.mMembers.size());
        for (auto* e:members.mMembers) values.push_back(static_cast<Unit*>(e));
        SortCarriers(values,int(values.size()),point);
        return values;
    };
    auto regular=sorted(normal);
    auto special=sorted(heavy);
    unsigned capacity=0;
    auto add=[&](Unit* unit) {
        auto* carrier=unit->mTransport;
        if (!carrier || carrier->StorageSlots()<=0) return false;
        capacity+=carrier->StorageSlots();
        out.Insert(unit);
        return true;
    };
    // The slot threshold can end the search before the requested number
    // of heavy carriers is reached. A failed search keeps partial output.
    if (experimentals>0) {
        for (auto* unit:special) {
            if (!add(unit)) continue;
            if (int(capacity)>=slots) return true;
            if (--experimentals<=0) break;
        }
        if (experimentals>0) return false;
    }
    for (auto* unit:regular)
        if (add(unit) && int(capacity)>=slots) return true;
    return false;
}

bool SelectCarriers(CPlatoon& platoon,UnitSet& out) {
    auto members=platoon.Units();
    int experimentals=0;
    unsigned slots=0;
    for (auto* member:members.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        if (unit->GetUnitBlueprint()->mTransport.mStorageSize<=0) return false;
        if (unit->HasCategory("EXPERIMENTAL")) ++experimentals;
        slots+=unit->GetUnitBlueprint()->mTransport.mStorageSize;
    }
    if (!slots) return false;
    return SelectCarriers(*platoon.mArmy,out,int(slots),experimentals,PlatoonPosition(platoon));
}

bool HasCarrierCapacity(const CPlatoon& platoon) {
    auto members=platoon.Units();
    unsigned needed=0,capacity=0;
    for (auto* member:members.mMembers) {
        auto* unit=static_cast<Unit*>(member);
        int size=unit->GetUnitBlueprint()->mTransport.mStorageSize;
        if (size>0) needed+=size;
        else if (!unit->mTransport) return false;
        auto* carrier=unit->mTransport;
        if (carrier && carrier->StorageSlots()>0) capacity+=carrier->StorageSlots();
    }
    return int(capacity)>=int(needed);
}
} // namespace Moho
