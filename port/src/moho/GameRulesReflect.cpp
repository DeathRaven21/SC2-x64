#include "GameRulesImpl.h"
#include "BlueprintType.h"
#include "RefDigest.h"
#include <cstring>
#include <ostream>

namespace Moho {
void RULES_RegisterReflection() {                                              // 0x106a330
    RegisterGameRules();
    BLUEPRINT_RegisterReflection();
    FOOTPRINT_RegisterReflection();
    static BlueprintType<RRuleGameRulesImpl> rules(                           // 0x5b76e0
        "RRuleGameRulesImpl",".?AVRRuleGameRulesImpl@Moho@@",
        [](BlueprintType<RRuleGameRulesImpl>& type) {
            type.Base<RRuleGameRules>();                                      // 0x5b7740 / 0x5cfc10
        });
}

void RRuleGameRulesImpl::UpdateDigest(gpg::MD5Context& context,std::ostream* trace) { // 0x5b7070
    if (trace) *trace<<"Named Footprints:\n";
    REF_UpdateDigest(context,gpg::REF_Make(&mFootprints),trace,1);             // 0x5d4940
    auto count=[&](std::size_t value) {
        auto n=std::uint32_t(value);
        context.Update(&n,sizeof n);
    };
    count(mBlueprints.size());
    for (const auto& bp:mBlueprints) {
        const char* name=bp->mBlueprintId.c_str();
        if (trace) *trace<<name<<":\n";
        context.Update(name,unsigned(std::strlen(name)+1));
        REF_UpdateDigest(context,gpg::REF_MakeDynamic(bp.get()),trace,1);
    }
    count(mUnits.size());
    count(mProjectiles.size());
    count(mProps.size());
    count(mMeshes.size());
}
} // namespace Moho
