#pragma once
#include "freshproduction_fixture.h"

namespace scripttransport {
using namespace freshproduction;
struct Trial : Plan {
    std::string create,probe;
    bool carrier;
    explicit Trial(U i):Plan(i,false,nullptr),carrier(i%2) {
        if (carrier) {
            records.insert(records.rfind("'MOBILE'"),"'PODSTAGINGPLATFORM',");
            records.insert(records.rfind("Defense="),"Transport={StorageSlots=7},");
        }
        create="actor=CreateInitialArmyUnit(1,'tank') assert(actor)";
        probe=R"lua(
local drop=actor.TransportDetachAllUnits
assert(drop(actor)==nil)
assert(actor:TransportDetachAllUnits(nil)==nil)
assert(actor:TransportDetachAllUnits(false)==nil)
assert(actor:TransportDetachAllUnits(true)==nil)
assert(drop(actor,0)==nil)
assert(drop(actor,1)==nil)
assert(drop(actor,'')==nil)
assert(drop(actor,{},false)==nil)
result=result..'D'
)lua";
    }
};
} // namespace scripttransport