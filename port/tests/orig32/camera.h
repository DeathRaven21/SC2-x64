#pragma once
#include "frustum.h"
#include "../float_fixture.h"
#include "../../include/gpg/Rect.h"
#include <cstddef>

namespace camera32 {
using namespace planes32;
using gpg::Matrix3;
using gpg::Matrix4;
using gpg::Vector3;
using gpg::Rect2f;
using floats::Bits;

struct Point2 { float x,y; };
struct Rotation { float w,x,y,z; };

inline Matrix4 RigidInverse(const Matrix4& m) {
    Matrix4 v{};
    Call(0x51fe90,{P(&v),P(&m)});
    return v;
}
inline Matrix4 LookAtMatrix(Vector3 eye,Vector3 target,Vector3 up) {
    Matrix4 v{};
    Call(0x520a00,{P(&target),P(&eye)},{P(&v),P(&up)});
    return v;
}
inline Matrix4 LookAtView(Vector3 eye,Vector3 target,Vector3 up) {
    Matrix4 v{};
    Call(0x520c60,{P(&up),0,0,0,P(&v)},{P(&eye),P(&target)});
    return v;
}
inline Rotation RotationFromMatrix(const Matrix3& m) {
    Rotation q{};
    Call(0x5223c0,{0,P(&q)},{P(&m)});
    return q;
}
inline Rotation RotationFromAxes(const Matrix3& m) {
    Rotation q{};
    Call(0x522570,{0,P(&q)},{P(&m)});
    return q;
}
inline Matrix4 Perspective(float x,float y,float a,float b,float aspect) {
    Matrix4 result{};
    Call(0x520ff0,{0,P(&result)},{Bits(x),Bits(y),Bits(a),Bits(b),Bits(aspect)});
    return result;
}

struct Camera {
    inline static float& defaultLOD=*reinterpret_cast<float*>(0x15277ec);
    inline static float& fpsFov=*reinterpret_cast<float*>(0x1526a18);
    Pose pose{};
    struct { Matrix4 projection,view,viewProjection; } matrices{};
    Matrix4 inverseProjection{},inverseView{},inverseViewProjection{};
    unsigned spare=0;
    Frustum local,world;
    float lod{};
    gpg::Vector4 width{},scaled{},pixel{};
    Point2 origin{},size{};

    Camera() { Call(0x48d830,{},{P(this)}); }
    Camera(const Pose& p,const Matrix4& projection) { Call(0x48d960,{},{P(this),P(&p),P(&projection)}); }
    void Update(const Pose& p,const Matrix4& projection) { Call(0x48da50,{},{P(this),P(&p),P(&projection)}); }
    void SetPose(const Pose& p) { Call(0x48e580,{P(this),0,P(&p)}); }
    void SetProjection(const Matrix4& m) { Call(0x48e590,{P(this),P(&m)}); }
    void SetLOD(float v) { Call(0x48e4a0,{P(this),0,0,0,0,0,Bits(v)}); }
    void SetViewport(Point2 pos,Point2 extent) { Call(0x48ee10,{0,P(&extent),P(&pos)},{P(this)}); }
    void SetFPS(float aspect) { Call(0x48edb0,{0,0,P(this)},{Bits(aspect)}); }
    void SetOrthographic(int w,int h,float a,float b) {
        Call(0x48ec50,{unsigned(h),unsigned(w),0,0,0,0,0,0,0,Bits(a)},{P(this),Bits(b)});
    }
    void SetLookAt(Vector3 eye,Vector3 target,Vector3 up) {
        Call(0x48eb80,{P(&up),0,0,0,0,P(this)},{P(&eye),P(&target)});
    }
    Ray ScreenRay(Point2 p,Rect2f v) const {
        Ray r{};
        Call(0x48e5a0,{P(&p),0,P(this),0,P(&r),0,0,Bits(v.x0),Bits(v.x1),0,Bits(v.y0),Bits(v.y1)});
        return r;
    }
    Ray ScreenRay(Point2 p) const {
        Ray r{};
        Call(0x48e6c0,{P(&p),0,P(this)},{P(&r)});
        return r;
    }
    Point2 Project(Vector3 p,Rect2f v) const {
        Point2 out{};
        Call(0x48e700,{P(&p),P(this),0,0,P(&out)},{Bits(v.x0),Bits(v.x1),Bits(v.y0),Bits(v.y1)});
        return out;
    }
    Point2 Project(Vector3 p) const {
        Point2 out{};
        Call(0x48e780,{P(this),P(&p),0,0,P(&out)});
        return out;
    }
    Frustum Selection(Rect2f v) const {
        Frustum f;
        Call(0x48e830,{0,0,0,0,0,P(this)},{P(&f),P(&v)});
        return f;
    }
};
static_assert(offsetof(Camera,local)==0x1a0 && offsetof(Camera,lod)==0x520 && sizeof(Camera)==0x564);
} // namespace camera32
