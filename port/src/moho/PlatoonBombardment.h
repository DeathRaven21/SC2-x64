#pragma once
#include "PlatoonTask.h"
#include "gpg/Geometry.h"

namespace Moho {
class Unit;
class AiSkirmishStrategicManager;

// Prefer the most valuable enemy within both the selected influence cell's
// neighborhood and the firing platoon's own weapon radius.
Unit* FindBombardmentTarget(const AiSkirmishStrategicManager&,const gpg::Vector3& point,
                            float radius,const gpg::Vector3& origin,float range); // 0x965590

class PlatoonBombardmentTask : public PlatoonTask {
public:
    int Execute() override;
    gpg::Vector3 mPosition{};                                                  // +0x40
    float mRange=0;                                                             // +0x4c
protected:
    explicit PlatoonBombardmentTask(bool tactical) : mTactical(tactical) {}
    PlatoonBombardmentTask(PlatoonTask&,bool tactical);
private:
    bool mTactical;
    void Select(const AiSkirmishStrategicManager&);
};

class PlatoonArtilleryTask final : public PlatoonBombardmentTask {
public:
    PlatoonArtilleryTask() : PlatoonBombardmentTask(false) {}
    explicit PlatoonArtilleryTask(PlatoonTask& parent) : PlatoonBombardmentTask(parent,false) {}
};

class PlatoonTMLTask final : public PlatoonBombardmentTask {
public:
    PlatoonTMLTask() : PlatoonBombardmentTask(true) {}
    explicit PlatoonTMLTask(PlatoonTask& parent) : PlatoonBombardmentTask(parent,true) {}
};
} // namespace Moho
