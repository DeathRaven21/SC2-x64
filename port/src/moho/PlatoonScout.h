#pragma once
#include "PlatoonTask.h"
#include "gpg/Geometry.h"
#include <vector>

namespace Moho {
class Unit;
class AiSkirmishStrategicManager;
struct AiSkirmishIntelData;
void SortScoutPoints(std::vector<AiSkirmishIntelData>&,const gpg::Vector3&,int budget); // 0x96e0b0
gpg::Vector3 SelectScoutPoint(AiSkirmishStrategicManager&,CPlatoon&);           // 0x965ab0

class PlatoonAirScoutTask final : public PlatoonTask {
public:
    PlatoonAirScoutTask()=default;
    explicit PlatoonAirScoutTask(PlatoonTask& parent) : PlatoonTask(&parent) {} // 0x8d53d0
    int Execute() override;                                                  // 0x8d4f10
    gpg::Vector3 mDestination{};                                             // +0x40
};

class PlatoonLandScoutTask final : public PlatoonTask {
public:
    PlatoonLandScoutTask()=default;                                          // 0x8d5460
    explicit PlatoonLandScoutTask(PlatoonTask&);                             // 0x8d54a0
    int Execute() override;                                                  // 0x8d58d0
    ScopedWeakPtr<Unit> mTarget;                                              // +0x40
    gpg::Vector3 mDestination{};                                             // +0x48
    float mSearchRadius=35.f;                                                // +0x54
};
} // namespace Moho
