#pragma once
#include "LuaObject.h"

namespace Moho {
class CBackgroundTaskControl;
class RRuleGameRulesImpl;

// The original scope populates TLS +4 and +0x14 around RuleInit and
// ReloadBlueprint. Its destructor clears both slots.
class RuleLoadScope {
public:
    RuleLoadScope(RRuleGameRulesImpl&,CBackgroundTaskControl*);                // 0x5b3100
    ~RuleLoadScope();                                                         // 0x5b3120
    RuleLoadScope(const RuleLoadScope&)=delete;
    RuleLoadScope& operator=(const RuleLoadScope&)=delete;
    static RRuleGameRulesImpl* Rules();
    static CBackgroundTaskControl* Control();
};

extern const LuaBinding RuleUtilityBindings[2];
LuaObject CallForResult(const LuaObject&);                                    // 0x5baec0
LuaObject GetDefaultPlayerOptions(lua_State*);                                // 0x5b7a50
} // namespace Moho
