#pragma once
#include "EntityCategory.h"
#include <map>
#include <string>

namespace Moho {
void MergeCategory(EntityCategory& result,const EntityCategory& term);           // 0x5b7cc0

class CategoryMap {
public:
    explicit CategoryMap(RRuleGameRules*);                                    // 0x605b90
    void Add(const std::string& name,const RBlueprint&);                       // 0x606020
    void Add(const std::string& name,unsigned ordinal);
    const EntityCategory& Lookup(const std::string& name) const;                // 0x606d10
    EntityCategory Parse(const char* expression) const;                         // 0x605c90
    const std::map<std::string,EntityCategory>& Entries() const { return categories; }
private:
    std::map<std::string,EntityCategory> categories;
    EntityCategory empty;
    RRuleGameRules* rules;
};
} // namespace Moho
