#pragma once
#include "PointBoxDistance.h"

namespace Moho::draw {

// Both references are borrowed. Translated queries work on temporary geometry.
class DistVector3Segment3 final : public Distance3f {                          // 0x130b4a8
public:
    DistVector3Segment3(const Vec& point,const Segment3f& segment)              // 0xda5050
        : mPoint(point), mSegment(segment) {}
    ~DistVector3Segment3() override=default;                                   // 0x78cc40
    const Vec& GetVector() const { return mPoint; }                            // 0xda5090
    const Segment3f& GetSegment() const { return mSegment; }                   // 0xda50b0
    using Distance3f::Get;
    using Distance3f::GetSquared;
    float Get(float time,Vec v0,Vec v1) const override;                        // 0xda50d0
    double Get() override { return DistanceRoot(GetSquared()); }                       // 0xda51f0
    float GetSquared(float time,Vec v0,Vec v1) const override;                 // 0xda5220
    float GetSquared() override;                                               // 0xda5340
private:
    const Vec& mPoint;
    const Segment3f& mSegment;
};

} // namespace Moho::draw
