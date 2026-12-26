#pragma once
#include "DrawBox.h"
#include "SimPrecision.h"

namespace Moho::draw {

// The interval queries retain only the selected time. Their samples run
// on temporary translated geometry and leave the static closest pair alone.
class Distance3f {
public:
    using Vec=gpg::Vector3;
    static double DistanceRoot(float square) {
        return SimPrecision::Single() ? std::sqrt(square) : Sqrt(square);
    }
    Distance3f();                                                              // 0xda30c0
    virtual ~Distance3f()=default;                                             // 0xda28f0, 0xda41a0
    virtual float Get(float first,float last,Vec v0,Vec v1);                   // 0xda2910
    virtual float Get(float time,Vec v0,Vec v1) const=0;
    virtual double Get()=0;
    virtual float GetSquared(float first,float last,Vec v0,Vec v1);            // 0xda2bf0
    virtual float GetSquared(float time,Vec v0,Vec v1) const=0;
    virtual float GetSquared()=0;
    virtual float GetDerivative(float time,Vec v0,Vec v1) const;               // 0xda2ed0
    virtual float GetDerivativeSquared(float time,Vec v0,Vec v1) const;        // 0xda2f50

    void SetDifferenceStep(float step);                                        // 0xda2fb0
    float GetDifferenceStep() const { return mStep; }                          // 0xda3000
    float GetContactTime() const { return mTime; }                             // 0xda3020
    const Vec& GetClosestPoint0() const { return mClosest[0]; }                 // 0xda3040
    const Vec& GetClosestPoint1() const { return mClosest[1]; }                 // 0xda3060
    bool HasMultipleClosestPoints0() const { return mMultiple[0]; }           // 0xda3080
    bool HasMultipleClosestPoints1() const { return mMultiple[1]; }           // 0xda30a0

    int MaxIterations=8;
    float ZeroThreshold=1.e-6f;

protected:
    float mTime;
    Vec mClosest[2]{};
    bool mMultiple[2]{};

private:
    float mStep,mInvStep;
    float Minimum(float first,float last,Vec v0,Vec v1,bool squared);
};

// The query borrows the vector and box for its lifetime.
class DistVector3Box3 final : public Distance3f {                              // 0x130b324
public:
    DistVector3Box3(const Vec& point,const Box3f& box)                         // 0xd997e0
        : mPoint(point),mBox(box) {}
    const Vec& GetVector() const { return mPoint; }                            // 0xd99820
    const Box3f& GetBox() const { return mBox; }                               // 0xd99840
    using Distance3f::Get;
    using Distance3f::GetSquared;
    float Get(float time,Vec v0,Vec v1) const override;                        // 0xd99860
    double Get() override { return DistanceRoot(GetSquared()); }                       // 0xd99980
    float GetSquared(float time,Vec v0,Vec v1) const override;                 // 0xd999b0
    float GetSquared() override;                                               // 0xd99ad0

private:
    const Vec& mPoint;
    const Box3f& mBox;
};

Box3f LoadBox(gpg::Vector3 center,const gpg::Vector3 (&axes)[3],
              gpg::Vector3 extent);                                           // 0x706390
bool Contains(const Box3f&,gpg::Vector3 point);                               // 0xd9c0a0

} // namespace Moho::draw
