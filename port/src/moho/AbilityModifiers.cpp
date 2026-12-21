#include "AbilityModifiers.h"
#include "AbilityBlueprint.h"
#include "CAiBrain.h"
#include "CommandControl.h"
#include "CommandCosts.h"
#include "SimArmy.h"
#include "SimEconomy.h"
#include "Unit.h"
#include "gpg/Str.h"
#include <stdexcept>

namespace Moho {
namespace {
EEconResource Resource(const std::string& text) {
    ECON_RegisterReflection();
    EEconResource id{};
    auto ref=gpg::REF_Make(&id);
    if (!ref.mType->SetLexical(ref,text.c_str()) || unsigned(id)>=3)
        throw std::invalid_argument("unknown ability resource: "+text);
    return id;
}
} // namespace

bool ApplyAbilityResources(Unit& unit,const RAbilityBlueprint& bp,const RAbilityBlueprintResourceEvent& event) {
    auto* army=unit.mArmy;
    auto* economy=army ? army->GetEconomy():nullptr;
    if (!economy) throw std::logic_error("ability owner has no economy");
    auto stored=economy->mTotals.mValues[0];
    bool paid=false;
    if (event.mSourceAmount>0 && !event.mSourceType.empty()) {
        auto resource=Resource(event.mSourceType);
        if (stored[resource]>=event.mSourceAmount) {
            SEconValue request{};
            request[resource]=event.mSourceAmount;
            army->GetEconomy()->Take(request);
            if (auto* brain=army->GetBrain();brain && brain->mCommandSpending)
                army->GetBrain()->mCommandSpending->Record(unit,request);
            paid=true;
        }
    }
    if (event.mTargetAmount>0 && !event.mTargetType.empty() &&
        (!bp.HasCondition(EAACT_Resource) || paid)) {
        SEconValue grant{};
        grant[Resource(event.mTargetType)]=event.mTargetAmount;
        army->GetEconomy()->Give(grant,false);
        return true;
    }
    return paid;
}

void CaptureAbilityStates(Unit& unit,std::vector<AbilityEnableState>& saved) {
    for (auto& info:unit.mUnitVariable.mAbilities)
        if (info.mBlueprint) saved.emplace_back(info.mBlueprint->mResourceId.mName,info.mEnabled);
}

void RestoreAbilityStates(Unit& unit,const std::vector<AbilityEnableState>& saved) {
    // Restoring is additive. Already enabled entries stay enabled even if
    // their previous value was false.
    for (const auto& entry:saved) {
        auto* item=FindUnitAbility(unit,entry.mAbilityId);
        if (item && !item->mEnabled && entry.mEnabled) item->SetEnabled(true);
    }
}

void ApplyAbilityStates(Unit& unit,const RAbilityBlueprintAbilityStateEvent& event) {
    auto set=[&](const std::vector<std::string>& ids,bool enabled) {
        for (const auto& id:ids)
            if (auto* item=FindUnitAbility(unit,gpg::STR_ToLower(id.c_str()))) item->SetEnabled(enabled);
    };
    set(event.mEnable,true);
    set(event.mDisable,false);
}
} // namespace Moho
