#pragma once
#include "IssueCommand.h"

namespace Moho {
class Prop;
class RRuleGameRules;

bool IsRepairTarget(const Unit*);                                             // 0x659220
bool IsReclaimTarget(const Prop*,RRuleGameRules&);                            // 0x6590e0

} // namespace Moho
