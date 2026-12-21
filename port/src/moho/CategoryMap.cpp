#include "CategoryMap.h"
#include "GameRules.h"
#include "gpg/Str.h"

namespace Moho {
CategoryMap::CategoryMap(RRuleGameRules* owner) : rules(owner) {
    empty.mHelper.mRules=owner;
}

void CategoryMap::Add(const std::string& name,const RBlueprint& blueprint) {
    Add(name,unsigned(blueprint.mBlueprintOrdinal));
}
void CategoryMap::Add(const std::string& name,unsigned ordinal) {
    auto p=categories.try_emplace(name);
    auto& category=p.first->second;
    if (p.second) category.mHelper.mRules=rules;
    category.mSet.Add(ordinal);
}

const EntityCategory& CategoryMap::Lookup(const std::string& name) const {
    auto it=categories.find(name);
    return it==categories.end() ? empty:it->second;
}

void MergeCategory(EntityCategory& result,const EntityCategory& term) {
    auto* rules=term.mHelper.mRules;
    // 0x5b7cc0 / 0x5cfcd0. The original visits each matching blueprint
    // through +0x1c in ordinal order and adds its current ordinal. Skip
    // missing entries for a native catalog still being assembled.
    const auto& set=term.mSet;
    for (auto pos=set.GetNext(~0u),end=set.Max();pos!=end;pos=set.GetNext(pos)) {
        if (auto* bp=rules ? rules->AtOrdinal(int(pos)):nullptr) result.Add(*bp);
    }
}

// 0x605c90. Only a literal space separates terms. Unknown names do not
// participate. The first known name seeds a clause, even with a minus sign.
EntityCategory CategoryMap::Parse(const char* expression) const {
    EntityCategory result=empty;
    if (!expression) return result;
    std::string clause,token;
    while (gpg::STR_GetToken(&expression,",",&clause)) {
        EntityCategory term=empty;
        bool seeded=false;
        const char* cursor=clause.c_str();
        while (gpg::STR_GetToken(&cursor," ",&token)) {
            bool subtract=token.front()=='-';
            if (subtract) gpg::STR_Replace(&token,"-","");
            auto found=categories.find(token);
            if (found==categories.end()) continue;
            if (!seeded) {
                term=found->second;
                seeded=true;
            } else if (subtract) term-=found->second;
            else term*=found->second;
        }
        MergeCategory(result,term);
    }
    return result;
}
} // namespace Moho
