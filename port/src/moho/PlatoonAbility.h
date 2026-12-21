#pragma once
#include "CommandList.h"

namespace Moho {
class CPlatoon;
class Sim;
class Unit;
struct CommandUnits;

// For an already admitted action, including the second phase at 0x909820.
void IssueUnitAbility(Sim&,Unit&,const std::string&);
void IssueUnitAbility(Sim&,const CommandUnits&,const std::string&);

CUnitCommandList PlatoonToggleAbility(CPlatoon&,const std::string&,bool active); // 0x847fd0
CUnitCommandList PlatoonAbility(CPlatoon&,const std::string&);                 // 0x8482c0
CUnitCommandList PlatoonAbility(CPlatoon&,const std::string&,const SCommandTarget&); // 0x848580
CUnitCommandList PlatoonAbility(CPlatoon&,const std::string&,const gpg::Vector3&); // 0x8488b0
} // namespace Moho
