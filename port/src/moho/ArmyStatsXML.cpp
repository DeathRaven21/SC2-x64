#include "ArmyStats.h"
#include "CAiBrain.h"
#include "GameRules.h"
#include "SimArmy.h"
#include "SimFrame.h"
#include "UnitBlueprint.h"
#include "gpg/Str.h"
#include <limits>
#include <set>

namespace Moho {
namespace {
int Count(float value) {
    return value>=-0x1p31f && value<0x1p31f ? int(value):std::numeric_limits<int>::min();
}
} // namespace

std::string CArmyStats::ToXML(const std::string& prefix) {
    auto* brain=Owner();
    if (!brain || !brain->mArmy || !brain->mSim || !brain->mSim->mRules) return {};
    const auto& army=brain->mArmy->mConstant;
    auto& rules=*brain->mSim->mRules;
    auto* pad=prefix.c_str();
    // Retail writes the original names and descriptions literally, even
    // when they contain characters with a special meaning in XML.
    auto out=gpg::STR_Printf("%s<Army index=\"%d\" name=\"%s\">\n",
                             pad,int(army.mIndex),army.mPlayerName.c_str());
    auto* active=CachedInt("Units_Active");
    auto* lost=CachedInt("Units_Killed");
    auto* killed=CachedInt("Enemies_Killed");
    auto* dealt=CachedInt("Units_TotalDamageDealt");
    auto* received=CachedInt("Units_TotalDamageReceive");

    // Only active units and enemy kills contribute keys. Even a zero
    // entry counts. The ordering is the simulation's blueprint pointer order.
    std::set<const RUnitBlueprint*> units;
    for (auto* item:{active,killed})
        for (const auto& [bp,value]:item->mByBlueprint)
            if (bp) units.insert(bp);
    out+=gpg::STR_Printf("%s    <UnitStats>\n",pad);
    for (auto* bp:units) {
        const auto& category=rules.LookupCategory(bp->mBlueprintId.c_str());
        const auto& econ=bp->mEconomy;
        out+=gpg::STR_Printf(
            "%s      <Unit id=\"%s\" type=\"%s\" built=\"%d\" lost=\"%d\" killed=\"%d\" "
            "damagedealt=\"%.2f\" damagereceived=\"%.2f\" masscost=\"%.2f\" energycost=\"%.2f\" buildtime=\"%.2f\"/>\n",
            pad,bp->mBlueprintId.c_str(),bp->mDescription.c_str(),
            Count(active->GetBlueprintStat(category)),Count(lost->GetBlueprintStat(category)),
            Count(killed->GetBlueprintStat(category)),dealt->GetBlueprintStat(category),
            received->GetBlueprintStat(category),econ.mMassValue,econ.mEnergyValue,econ.mBuildTime);
    }
    out+=gpg::STR_Printf("%s    </UnitStats>\n",pad);
    out+=gpg::STR_Printf("%s    <SummaryStats>\n",pad);
    for (const char* key:{"AIR","LAND","NAVAL","ENGINEER","ARTILLERY","ANTIAIR","TRANSPORTATION",
                         "STRUCTURE","FACTORY","ENERGYPRODUCTION","MASSPRODUCTION","DEFENSE",
                         "TECH1","TECH2","TECH3"}) {
        const auto& category=rules.LookupCategory(key);
        out+=gpg::STR_Printf("%s      <Category type=\"%s\" built=\"%d\" killed=\"%d\"/>\n",
                             pad,key,Count(active->GetBlueprintStat(category)),Count(killed->GetBlueprintStat(category)));
    }
    out+=gpg::STR_Printf("%s    </SummaryStats>\n",pad);
    out+=gpg::STR_Printf("%s    <EconomyStats>\n",pad);
    auto read=[&](const char* path) {
        auto* item=Find(path);
        return item ? StatFloat(*item):0.f;
    };
    out+=gpg::STR_Printf("%s      <Energy produced=\"%.2f\" consumed=\"%.2f\" storage=\"%.2f\"/>\n",pad,
        read("Economy_TotalProduced_Energy"),read("Economy_TotalConsumed_Energy"),read("Economy_MaxStorage_Energy"));
    out+=gpg::STR_Printf("%s      <Mass produced=\"%.2f\" consumed=\"%.2f\" storage=\"%.2f\"/>\n",pad,
        read("Economy_TotalProduced_Mass"),read("Economy_TotalConsumed_Mass"),read("Economy_MaxStorage_Mass"));
    out+=gpg::STR_Printf("%s    </EconomyStats>\n",pad);
    out+=gpg::STR_Printf("%s</Army>\n",pad);
    return out;
}
} // namespace Moho
