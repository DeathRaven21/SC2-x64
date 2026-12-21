#pragma once

namespace Moho {
class CAiBrain;
class RAiSkirmishEngineerBlueprint;
class Sim;
class SimArmy;
class Unit;

// Shared by ordinary engineer jobs and the commander platoon tasks.
void AnnounceEngineerJob(const RAiSkirmishEngineerBlueprint&,const Unit&,const SimArmy&,const Sim&);
void ReserveEngineerJob(const RAiSkirmishEngineerBlueprint&,Unit&,CAiBrain&);
} // namespace Moho
