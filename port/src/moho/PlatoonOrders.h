#pragma once
#include "Platoon.h"
#include "CommandList.h"

namespace Moho {
constexpr ESquadClass AllAssignedSquads=ESquadClass(6);
CUnitCommandList MovePlatoon(CPlatoon&,gpg::Vector3&,bool clear,bool includeTransports,
                             ESquadClass,bool formation);                      // 0x844210
void IssuePlatoonSelfDestruct(CPlatoon&,ESquadClass);                         // 0x843b80
void PatrolPlatoon(CPlatoon&,gpg::Vector3&);                                 // 0x843d80
CUnitCommandList AggressiveMovePlatoon(CPlatoon&,gpg::Vector3&);              // 0x843f90
CUnitCommandList MovePlatoonInRange(CPlatoon&,const gpg::Vector3&,float range); // 0x845250
CUnitCommandList AttackPlatoon(CPlatoon&,Entity&,bool clear,ESquadClass);      // 0x845710
CUnitCommandList AttackPlatoon(CPlatoon&,Entity&,ESquadClass);                // 0x8456e0
CUnitCommandList AttackPlatoonAtRange(CPlatoon&,Entity&,float range);          // 0x845bd0
CUnitCommandList AttackPlatoon(CPlatoon&,const gpg::Vector3& position);        // 0x846000
CUnitCommandList TeleportPlatoon(CPlatoon&,const gpg::Vector3&,ESquadClass);   // 0x848bc0
CUnitCommandList JumpPlatoon(CPlatoon&,const gpg::Vector3&);                  // 0x848da0
} // namespace Moho
