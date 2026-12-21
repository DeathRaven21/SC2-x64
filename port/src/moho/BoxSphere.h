#pragma once
#include "DrawBounds.h"

namespace Moho::draw {

class Intersector3f {                                                          // 0x130b2cc
public:
    using Vec=gpg::Vector3;
    enum Type { Empty=0, Point=1, Other=8 };
    Intersector3f()=default;                                                  // 0xd99550
    virtual ~Intersector3f()=default;                                         // 0xd994b0
    virtual bool Test(float,Vec,Vec) const { return false; }                  // 0xd994d0
    virtual bool Test() const { return false; }                               // 0xd994e0
    virtual bool Find(float,Vec,Vec) { return false; }                        // 0xd994f0
    virtual bool Find() { return false; }                                    // 0xd99500
    float GetContactTime() const { return mTime; }                            // 0xd99510
    Type GetIntersectionType() const { return mType; }                        // 0xd99530
protected:
    float mTime=0;
    Type mType=Empty;
};

// The box and sphere are borrowed. The dynamic query uses the box frame
// and the velocity of the sphere relative to the box.
class IntrBox3Sphere3 final : public Intersector3f {                           // 0x130b274
public:
    IntrBox3Sphere3(const Box3f& box,const gpg::Sphere& sphere)
        : mBox(box),mSphere(sphere) {}                                         // 0xd95fe0
    const Box3f& GetBox() const { return mBox; }                              // 0xd96060
    const gpg::Sphere& GetSphere() const { return mSphere; }                   // 0xd96080
    using Intersector3f::Test;
    using Intersector3f::Find;
    bool Test() const override;                                               // 0xd960a0
    bool Find(float maxTime,Vec boxVelocity,Vec sphereVelocity) override;      // 0xd963b0
    const Vec& GetContactPoint() const { return mPoint; }                      // 0xd96a50

    // Local coordinates, reflected into the positive octant. A return
    // value of -1 means initially overlapping, 0 miss, and 1 contact.
    static float VertexTime(Vec delta,Vec velocity,float radiusSq);             // 0xd96a70
    static float EdgeTime(Point2 delta,Point2 velocity,float speedSq,
                          float radiusSq);                                   // 0xd96b10
    int Face(Vec extent,Vec center,Vec velocity,Vec& point,bool initial);      // 0xd96b90
    int JustEdge(float y,Vec extent,Point2 deltaXZ,Vec velocity,Vec& point);    // 0xd96f50
    int Edge(Vec extent,Vec center,Vec velocity,Vec& point,bool initial);      // 0xd97190
    int Vertex(Vec extent,Vec center,Vec velocity,Vec& point);                 // 0xd97420

private:
    const Box3f& mBox;
    const gpg::Sphere& mSphere;
    Vec mPoint{};
};

} // namespace Moho::draw
