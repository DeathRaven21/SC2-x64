#pragma once
#include "camcursor_fixture.h"

namespace camfocus {
struct ViewCase : CursorCase {
    bool Controller() const { return t.n%4!=0; }
    bool FPS() const { return t.n%19==0; }
    bool Ortho() const { return t.n%5==2; }
    bool Mouse() const { return t.n%13==0; }
    bool Snap() const { return t.n%4!=1; }
    bool NIS() const { return t.n%7==3; }
    bool Focus() const { return t.n&8; }
    bool Target() const { return t.n&16; }
    bool Destroyed() const { return t.n%17==1; }
    bool Allow() const { return t.n%9==0; }
    bool FirstBlock() const { return t.n&64; }
    bool SecondBlock() const { return t.n&128; }
    bool ThirdBlock() const { return t.n&256; }
    bool SecondActive() const { return t.n%6==1; }
    bool ThirdActive() const { return t.n%6==3; }
    U Left() const { return t.n&32 ? 2500 : 0; }
    U Right() const { return t.n&4 ? 61050 : 0; }
    const char* Name() const {
        return t.n%13==5 ? "MiniMap" : t.n%11==7 ? "worldcamera" : "WorldCamera";
    }
    float Range() const { return t.n%23 ? t.distance : .875f; }
    float Pitch() const {
        const float special[]{-.25f,0.f,.01745329238474369f*30};
        return t.n%19<3 ? special[t.n%19] : t.tilt;
    }
    float Clip() const { return t.n&32 ? .5f:1.25f; }
    float CinematicClip() const { return t.n&16 ? 2.5f:3.25f; }
    struct Event { Vector3 position;float radius,maximum,minimum,duration; };
    Event Tremor() const {
        const float radius[]{2.f,40.f,100.f};
        return {t.Unit(t.n/4%4),radius[t.n%3],1.25f,.03f,t.n%7 ? 3.f:0.f};
    }
};

template<class Camera> void PrintView(const Camera& camera) {
    Print(camera.pose);
    Print(camera.matrices.projection);
    Print(camera.matrices.viewProjection);
}
} // namespace camfocus
