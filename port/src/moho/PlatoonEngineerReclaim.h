#pragma once
#include "PlatoonTask.h"
#include "gpg/Geometry.h"

namespace Moho {
class Entity;
class Unit;

struct ReclaimDistance {
    gpg::Vector3 point;
    bool operator()(const Entity*,const Entity*) const;                       // 0x8cf8a0
};
void SortReclaimTargets(Entity** first,Entity** last,int budget,gpg::Vector3); // 0x8d0e50

class PlatoonEngineerPatrolTask final : public PlatoonTask {
public:
    PlatoonEngineerPatrolTask()=default;
    explicit PlatoonEngineerPatrolTask(PlatoonTask& parent);                   // 0x8cf4b0
    int Execute() override;                                                   // 0x8cf910
    ScopedWeakPtr<Unit> mBuilder;                                             // +0x40
    gpg::Vector3 mPosition{};                                                 // +0x48
    int mStationary=0;                                                        // +0x54
};

class PlatoonEngineerReclaimTask final : public PlatoonTask {
public:
    PlatoonEngineerReclaimTask()=default;
    explicit PlatoonEngineerReclaimTask(PlatoonTask& parent);                  // 0x8cfe90
    int Execute() override;                                                   // 0x8d0270
    ScopedWeakPtr<Unit> mBuilder;                                             // +0x40
    ScopedWeakPtr<Entity> mTarget;                                            // +0x48
    gpg::Vector3 mPosition{};                                                 // +0x50
};
} // namespace Moho
