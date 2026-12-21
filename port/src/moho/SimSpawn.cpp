#include "SimSpawn.h"
#include "CAiBrain.h"
#include "EntityDB.h"
#include "EntityScript.h"
#include "Sim.h"
#include "SimArmy.h"
#include "Unit.h"
#include "UnitBlueprint.h"

namespace Moho {
SUnitCreationData::SUnitCreationData(SimArmy& army,RUnitBlueprint& bp,const VTransform& pose,
                                     int mode,Unit* builder,bool flag,const LuaObject& data)
    : mArmy(&army),mBlueprint(&bp),mPose(VTransform::Load(pose)),mFlag25(mode!=0),
      mMode(mode),mBuilder(builder),mFlag30(flag),mData(data) {}

SUnitCreationData::SUnitCreationData(SimArmy& army,RUnitBlueprint& bp,const gpg::Vector3& point,
                                     int mode,Unit* builder,bool flag,const LuaObject& data)
    :mArmy(&army),mBlueprint(&bp),mPose(VTransform::Load({1,0,0,0},point)),mFlag24(false),
     mFlag25(mode!=0),mMode(mode),mBuilder(builder),mFlag30(flag),mData(data) {}

float SimArmy::UnitCapUsed() const {
    float total=0;
    auto* sim=GetSim();
    if (sim && sim->mEntities) {
        for (auto& pair:sim->mEntities->ArmyRange(mConstant.mIndex)) {
            auto* unit=pair.second ? pair.second->AsUnit() : nullptr;
            if (!unit) break;
            if (!unit->HasState(40)) {
                if (auto* bp=unit->GetUnitBlueprint()) total+=bp->mGeneral.mCapCost;
            }
        }
    }
    return total;
}

Unit* SimSpawnService::CreateUnit(const SUnitCreationData& data,bool notify) {
    auto& army=*data.mArmy;
    // The loop in UnitCapUsed rounds at each iteration. Here the final
    // addition of the prospective cost runs on x87 before comparison.
    if (!army.IgnoreUnitCap() &&
        double(army.UnitCapUsed())+data.mBlueprint->mGeneral.mCapCost>army.UnitCap()) {
        if (notify) {
            if (auto* brain=army.GetBrain()) CallEntityMethod(*brain,"OnUnitCapLimitReached");
        }
        return nullptr;
    }
    return ConstructUnit(data);
}
} // namespace Moho
