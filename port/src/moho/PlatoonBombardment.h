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

class PlatoonBombardmentTask final : public PlatoonTask {
public:
    PlatoonBombardmentTask(PlatoonTask&,bool tactical);
    int Execute() override;
    gpg::Vector3 mPosition{};                                                  // +0x40
    float mRange;                                                             // +0x4c
private:
    bool mTactical;
    void Select(const AiSkirmishStrategicManager&);
};
} // namespace Moho
