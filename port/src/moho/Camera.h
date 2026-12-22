#pragma once
#include "DebugRender.h"
#include "Frustum.h"
#include "gpg/Rect.h"

namespace Moho::draw {

gpg::Matrix4 RigidInverse(const gpg::Matrix4&);                               // 0x51fe90
gpg::Matrix4 LookAtMatrix(gpg::Vector3 eye,gpg::Vector3 target,gpg::Vector3 up); // 0x520a00
gpg::Matrix4 LookAtView(gpg::Vector3 eye,gpg::Vector3 target,gpg::Vector3 up); // 0x520c60
Rotation RotationFromMatrix(const gpg::Matrix3&);                              // 0x5223c0
Rotation RotationFromAxes(const gpg::Matrix3&);                                // 0x522570
gpg::Matrix4 Perspective(float horizontal,float vertical,float nearZ,float farZ,float aspect); // 0x520ff0

struct Camera {
    // Backing values for cam_DefaultLOD and cam_FPSFOV.
    inline static float defaultLOD=1.f;
    inline static float fpsFov=75.f;

    Pose pose;
    DebugCamera matrices;
    gpg::Matrix4 inverseProjection,inverseView,inverseViewProjection;
    Frustum local,world;
    float lod=1;
    gpg::Vector4 width,scaled,pixel;
    Point2 origin{},size{1,1};

    Camera();                                                                  // 0x48d830
    Camera(const Pose&,const gpg::Matrix4& projection);                         // 0x48d960
    void Update(const Pose&,const gpg::Matrix4& projection);                    // 0x48da50
    void SetLOD(float factor);                                                 // 0x48e4a0
    void SetPose(const Pose& p) { Update(p,matrices.projection); }             // 0x48e580
    void SetProjection(const gpg::Matrix4& p) { Update(pose,p); }              // 0x48e590
    Ray ScreenRay(Point2,gpg::Rect2f viewport) const;                          // 0x48e5a0
    Ray ScreenRay(Point2 p) const { return ScreenRay(p,Viewport()); }          // 0x48e6c0
    Point2 Project(gpg::Vector3,gpg::Rect2f viewport) const;                   // 0x48e700
    Point2 Project(gpg::Vector3 p) const { return Project(p,Viewport()); }     // 0x48e780
    Frustum Selection(gpg::Rect2f rect) const;                                 // 0x48e830
    float PixelSize(gpg::Vector3 p) const {                                    // 0xa09ad0
        return pixel.z*p.z+pixel.y*p.y+pixel.x*p.x+pixel.w;
    }
    void SetLookAt(gpg::Vector3 eye,gpg::Vector3 target,gpg::Vector3 up);        // 0x48eb80
    void SetOrthographic(int width,int height,float nearZ,float farZ);           // 0x48ec50
    void SetFPS(float aspect);                                                 // 0x48edb0
    void SetViewport(Point2 origin,Point2 size);                               // 0x48ee10
private:
    gpg::Rect2f Viewport() const { return {origin.x,size.y+origin.y,size.x+origin.x,origin.y}; }
};

} // namespace Moho::draw
