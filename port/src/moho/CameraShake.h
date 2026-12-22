#pragma once
#include "gpg/Geometry.h"
#include <vector>

namespace Moho {
class SharedRandom;
struct SimFrame;

struct CameraShake {
    gpg::Vector3 mPosition;
    float mRadius,mMax,mMin,mDuration;
};
static_assert(sizeof(CameraShake)==28);

void AssignCameraShakes(std::vector<CameraShake>&,const std::vector<CameraShake>&); // 0x887b70
std::vector<CameraShake> CopyCameraShakes(const std::vector<CameraShake>&);         // 0x887a90

// One tremor at a time per view. The input event belongs to the sim frame,
// while the elapsed time and alternating direction follow the render clock.
class CameraShakeState {
public:
    void Enable(bool value) { enabled=value; }                                 // 0x9bb0f0
    void Start(const CameraShake&);                                            // 0x9bb100
    void Apply(const SimFrame&);
    void Advance(float seconds);                                               // 0x9be300
    float Strength(gpg::Vector3 focus) const;                                  // 0x9b98d0
    gpg::Vector3 Offset(gpg::Vector3 focus,SharedRandom* random=nullptr) const; // 0x9b9980
    const CameraShake& Source() const { return source; }
    float Elapsed() const { return elapsed; }
    float Sign() const { return sign; }
    float scale=1;
private:
    CameraShake source{};
    float elapsed=0,sign=1;
    bool enabled=true;
};
} // namespace Moho
