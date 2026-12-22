#pragma once
#include "BoxCircle.h"

namespace Moho::draw {
struct Ray2f {
    Point2 origin,direction;
};

Box2f MakeBox2(Point2 center,Point2 axis0,Point2 axis1,float x,float y);        // 0xb30d40
Point2 Perpendicular(Point2);                                                 // 0xb466a0

class IntrRay2Box2 final : public Intersector2f {
public:
    IntrRay2Box2(const Ray2f& ray,const Box2f& box)                            // 0xdacbb0
        : mRay(ray),mBox(box) {}
    const Ray2f& GetRay() const { return mRay; }                              // 0xdacc30
    const Box2f& GetBox() const { return mBox; }                              // 0xdacc50
    using Intersector2f::Test;
    using Intersector2f::Find;
    bool Test() const override;                                               // 0xdacc70
    bool Find() override;                                                     // 0xdace50
    int GetQuantity() const { return mQuantity; }                             // 0xdaceb0
    const Point2& GetPoint(int i) const { return mPoints[i]; }                 // 0xdaced0

    static bool Clip(float denom,float numer,float& start,float& end);         // 0xdd6fb0
    static bool DoClipping(float start,float end,const Ray2f&,const Box2f&,
                           bool solid,int& count,Point2* points,Type&);       // 0xdd7080
private:
    const Ray2f& mRay;
    const Box2f& mBox;
    int mQuantity=0;
    Point2 mPoints[2]{};
};
} // namespace Moho::draw
