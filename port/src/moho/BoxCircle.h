#pragma once
#include "DrawMath.h"

namespace Moho::draw {

struct Box2f {
    Point2 center,axis[2];
    float extent[2];
};

struct Circle2f {
    Point2 center;
    float radius;
};

class Distance2f {
public:
    using Vec=Point2;
    Distance2f();                                                              // 0xda2880
    virtual ~Distance2f()=default;                                             // 0xda20b0, 0xda4170
    virtual float Get(float first,float last,Vec v0,Vec v1);                   // 0xda20d0
    virtual float Get(float time,Vec v0,Vec v1) const=0;
    virtual double Get()=0;
    virtual float GetSquared(float first,float last,Vec v0,Vec v1);            // 0xda23b0
    virtual float GetSquared(float time,Vec v0,Vec v1) const=0;
    virtual float GetSquared()=0;
    virtual float GetDerivative(float time,Vec v0,Vec v1) const;               // 0xda2690
    virtual float GetDerivativeSquared(float time,Vec v0,Vec v1) const;        // 0xda2710

    void SetDifferenceStep(float step);                                        // 0xda2770
    float GetDifferenceStep() const { return mStep; }                          // 0xda27c0
    float GetContactTime() const { return mTime; }                             // 0xda27e0
    const Vec& GetClosestPoint0() const { return mClosest[0]; }                 // 0xda2800
    const Vec& GetClosestPoint1() const { return mClosest[1]; }                 // 0xda2820
    bool HasMultipleClosestPoints0() const { return mMultiple[0]; }           // 0xda2840
    bool HasMultipleClosestPoints1() const { return mMultiple[1]; }           // 0xda2860

    int MaxIterations=8;
    float ZeroThreshold=1.e-6f;

protected:
    float mTime;
    Vec mClosest[2]{};
    bool mMultiple[2]{};

private:
    float mStep,mInvStep;
};

class DistVector2Box2 final : public Distance2f {                              // 0x130b7c0
public:
    DistVector2Box2(const Point2& point,const Box2f& box)                      // 0xdd6240
        : mPoint(point),mBox(box) {}
    const Point2& GetVector() const { return mPoint; }                         // 0xdd6280
    const Box2f& GetBox() const { return mBox; }                               // 0xdd62a0
    using Distance2f::Get;
    using Distance2f::GetSquared;
    float Get(float time,Point2 v0,Point2 v1) const override;                  // 0xdd62c0
    double Get() override { return Sqrt(GetSquared()); }                       // 0xdd63e0
    float GetSquared(float time,Point2 v0,Point2 v1) const override;           // 0xdd6410
    float GetSquared() override;                                               // 0xdd6530
private:
    const Point2& mPoint;
    const Box2f& mBox;
};

class Intersector2f {                                                          // 0x130b2b4
public:
    enum Type { Empty=0, Point=1, Segment=2, Other=8 };
    Intersector2f()=default;                                                  // 0xd99480
    virtual ~Intersector2f()=default;                                         // 0xd993e0
    virtual bool Test(float,Point2,Point2) const { return false; }            // 0xd99400
    virtual bool Test() const { return false; }                               // 0xd99410
    virtual bool Find(float,Point2,Point2) { return false; }                  // 0xd99420
    virtual bool Find() { return false; }                                    // 0xd99430
    float GetContactTime() const { return mTime; }                            // 0xd99440
    Type GetIntersectionType() const { return mType; }                        // 0xd99460
protected:
    float mTime=0;
    Type mType=Empty;
};

class IntrBox2Circle2 final : public Intersector2f {                          // 0x130b534
public:
    IntrBox2Circle2(const Box2f& box,const Circle2f& circle)                   // 0xdaa050
        : mBox(box),mCircle(circle) {}
    const Box2f& GetBox() const { return mBox; }                              // 0xdaa0d0
    const Circle2f& GetCircle() const { return mCircle; }                      // 0xdaa0f0
    using Intersector2f::Test;
    using Intersector2f::Find;
    bool Test() const override;                                               // 0xdaa110
    bool Find(float,Point2 boxVelocity,Point2 circleVelocity) override;        // 0xdaa1c0
    const Point2& GetContactPoint() const { return mPoint; }                  // 0xdaa5f0
private:
    const Box2f& mBox;
    const Circle2f& mCircle;
    Point2 mPoint{};
};

} // namespace Moho::draw
