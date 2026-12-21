#include "../src/moho/AbilityTypes.h"
#include "../src/moho/GameRules.h"
#include "blueprint_vector.h"

namespace abilityvec {
using namespace Moho;
using Strings=std::vector<std::string>;

static void Text(Strings& v,U code,bool fill) {
    U count=code%3;
    if (fill) v.resize(count);
    Check(v.size()==count);
    for (U i=0;i<count;++i) {
        if (fill) v[i]=Label(code,i);
        Check(v[i]==Label(code,i));
    }
}

static void Sample(RAbilityBlueprintActivationConditions& item,U code,bool fill) {
    auto condition=EAbilityActivateConditionType(code%4);
    auto mask=(std::uint64_t(code)<<32)|~code;
    if (fill) {
        item.mConditionType=condition;
        item.mUnitStateMask=mask;
    }
    Check(item.mConditionType==condition && item.mUnitStateMask==mask);
    Text(item.mUnitStateRestrictions,code,fill);
}

static void Sample(RAbilityBlueprintEffectDefinition& item,U code,bool fill) {
    if (fill) {
        item.mScale=code+0.5f;
        item.mAttached=code&1;
        item.mUseOwnerArmy=code&2;
    }
    Check(item.mScale==code+0.5f && item.mAttached==bool(code&1) && item.mUseOwnerArmy==bool(code&2));
    Text(item.mBones,code,fill);
    Text(item.mEmitters,code+1,fill);
}

static void Sample(RAbilityBlueprintUnitStateEvent& item,U code,bool fill) {
    Text(item.mEnable,code,fill);
    Text(item.mDisable,code+1,fill);
}

} // namespace abilityvec
int main(int argc,char** argv) {
    using namespace abilityvec;
    U n=argc>1 ? unsigned(std::atoi(argv[1])) : 384;
    ABILITY_RegisterTypes();
    RegisterGameRules();
    Check(gpg::RTYPE_Of<RRuleGameRules>()!=nullptr);
    Cases<Driver<RAbilityBlueprintActivationConditions,Sample>>(n,"abilityvec64.tmp",0);
    Cases<Driver<RAbilityBlueprintEffectDefinition,Sample>>(n,"abilityvec64.tmp",1);
    Cases<Driver<RAbilityBlueprintUnitStateEvent,Sample>>(n,"abilityvec64.tmp",2);
}
