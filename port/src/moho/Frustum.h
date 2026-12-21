#pragma once
#include "DrawMath.h"
#include "gpg/Collision.h"
#include "gpg/fastvector.h"

namespace Moho::draw {

// The camera packs its rotation scalar first, followed by the world position.
struct Pose {
    Rotation rotation;
    gpg::Vector3 position;
    static Pose Load(const Rotation& rotation,gpg::Vector3 position);           // 0x490190
    static Pose Load(const Pose& p) { return Load(p.rotation,p.position); }    // 0x48fad0, 0x48fbd0
    Pose Inverse() const;                                                      // 0x48fb10
    gpg::Matrix4 ToMatrix() const;                                             // 0x51fd20
};

struct Ray {
    gpg::Vector3 origin,direction;
    float minimum,maximum;
    static Ray Between(gpg::Vector3 start,gpg::Vector3 end);                    // 0x48f8b0
};

gpg::Vector4 LoadVector(const gpg::Vector4&);                                   // 0x48f630
gpg::Plane NormalizePlane(gpg::Vector4);                                       // 0x48d790
gpg::Vector3 ProjectPoint(const gpg::Matrix4&,gpg::Vector3);                   // 0x5207d0
gpg::Segment ProjectSegment(const gpg::Matrix4&,gpg::Segment);                 // 0x521140

// 0x4900e0, 0x48f7f0. Six inline entries per array. Clipping can add planes.
struct Frustum {
    gpg::fastvector_n<gpg::Plane,6> planes;
    gpg::fastvector_n<gpg::Vector4,6> equations,negative,positive;
    void Rebuild();                                                            // 0x49a700
    void Reset();                                                              // 0x48fe80
};

} // namespace Moho::draw
