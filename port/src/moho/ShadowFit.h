#pragma once
#include "Frustum.h"
#include <array>

namespace Moho::draw::shadow {
using Points=std::array<Point2,8>;
struct Line {
    Point2 a,b;
    Line Perpendicular() const;                                              // 0xa09b60
    Line Through(Point2) const;                                               // 0xa09bb0
    double SignedDistance(Point2) const;                                     // 0xa09d00
    bool Crossing(Line,Point2& out) const;                                   // 0xa09d80
};
float Orientation(Point2 a,Point2 b,Point2 origin);                           // 0xa09ed0
bool Before(Point2 a,Point2 b);                                               // 0xa0a030
Point2 Intersection(Point2 a,Point2 b,Point2 c,Point2 d);                    // 0xa0a590

struct Hull {
    Points points{};
    unsigned count=0;
    Point2 Farthest(Point2 a,Point2 b) const;                                 // 0xa09bf0
    float Area() const;                                                       // 0xa0b670
};

Hull Silhouette(const Points&);                                               // 0xa0a090
gpg::Matrix3 Trapezoid(Point2 nearLeft,Point2 nearRight,
                       Point2 farLeft,Point2 farRight);                       // 0xa0a670
gpg::Matrix4 TrapezoidMatrix(Point2 nearLeft,Point2 nearRight,
                             Point2 farLeft,Point2 farRight);                 // 0xa0aa60
struct Fit {
    Point2 nearA,nearB,farA,farB,centerNear,centerFar;
    float width,offset;
    gpg::Matrix3 Project(const Points&,float percent) const;                   // 0xa0ab00
};

gpg::Matrix4 Warp(const gpg::Matrix4& light,const gpg::Matrix4& full,const gpg::Matrix4& focus,
                  gpg::Vector3 eye,float nearZ,int resolution,float percent=88); // 0xa0b7a0
} // namespace Moho::draw::shadow
