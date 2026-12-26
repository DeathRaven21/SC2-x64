#pragma once
#include "Camera.h"
#include "CameraClock.h"
#include "CameraInput.h"
#include <memory>
#include <optional>
#include "CameraShake.h"
#include "ScriptEvent.h"
#include "UserWorldInput.h"
#include <functional>
#include <string>
#include <vector>

namespace Moho {
class STIMap;
class CameraList;

struct CameraTrackingEvent {
    std::string camera;
    bool tracking;
};

struct CameraKey {
    gpg::Vector3 focus{};
    float distance=0,pitch=0,yaw=0,fov=0;
};

// The host owns the terrain and any resources captured by callbacks.
// Without an explicit clock the camera uses elapsed frame time.
struct CameraTracking {
    explicit CameraTracking(CTaskEvent& event) : complete(event) {}
    std::string name="WorldCamera";
    const STIMap* terrain=nullptr;
    std::function<bool(const UserUnit&,draw::Box3f&)> bounds;
    std::function<draw::Pose(const UserEntity&,float,int)> pose;
    std::function<float()> clock;
    std::function<void(gpg::Vector3)> setCursor;
    Broadcaster<const CameraTrackingEvent&> changes;
    float elapsed=0;
    float entityBoxExpand=30;                                                 // cam_EntityBoxExpand
    gpg::AxisAlignedBox box{};                                                 // +0xc08
    std::vector<ScopedWeakPtr<UserEntity>> subjects;                           // +0xc20
    std::size_t current=0;                                                     // +0xc2c
    int bone=-1;
    float delay=0;
    bool waiting=false;
    bool customTangents=false;                                                // +0xc4c
    CameraKey start{},outgoing{},incoming{};
    float duration=0,rotationDuration=0,startTime=0;
    float targetFov=0;
    float turnsPerSecond=0,distancePerSecond=0;
    CTaskEvent& complete;                                                     // CameraImpl event at +0x0c
    float pitchOffset=0;                                                      // +0xc50
    int easing=0;                                                              // +0xcdc
};

struct CameraSettings {
    float nearZoom=18,farZoom=-1,zoomAmount=.4f;
    float spinSpeed=360,minPitch=.1f;
    float controllerNearZoom=36,extraWidth=1.1f;
    bool spinPitch=true;
    float nearFov=60,farFov=60,nearPitch=40,farPitch=89.9f;
    float zoomRate=5,minimumRate=.5f;
    bool zoomToCursor=true,adjustClamp=false;
    float clampFactor=3;
};

// RCamCamera mouse operations and the two camera views of CameraImpl.
// Target distance and the currently displayed distance advance separately.
class CameraImpl final : public WorldCamera, public CScriptEvent {
public:
    explicit CameraImpl(int width,int height);
    ~CameraImpl() override;                                                    // 0x9bc080
    static void RegisterReflection();                                         // 0x9c1580
    gpg::RType* GetClass() const override;                                     // 0x9b9b70
    gpg::RRef GetDerivedObjectRef() override;                                  // 0x9b9b90
    const char* Name() const { return tracking.name.c_str(); }                 // 0x9b9bb0
    void SetOrthographic(bool v) { orthographic=v; }                           // 0x9b9be0
    bool IsOrthographic() const { return orthographic; }                       // 0x9b9bf0
    gpg::Vector3 ScreenToWorld(draw::Point2,bool includePlane) const;          // 0x9b9e10
    void SetAbsoluteCoords(bool);                                              // 0x9ba0f0
    void SetAccMode(const char*);                                              // 0x9baa20
    gpg::Vector3 Target() const;                                               // 0x9bb3d0
    gpg::AxisAlignedBox TargetBounds() const;                                  // 0x9bb400
    draw::Camera& View() { return mCamera; }                                   // 0x9b9bd0
    const draw::Camera& View() const { return mCamera; }
    draw::Camera& OtherView() { return mOther; }
    const draw::Camera& OtherView() const { return mOther; }
    void CenterCursor();                                                       // 0x9c06a0
    gpg::Vector3 SnapLine(gpg::Vector3,const draw::Camera&) const;            // 0x9c0830
    void SetViewport(draw::Point2 origin,draw::Point2 size);                    // 0x9b9c50
    void GetViewport(draw::Point2& origin,draw::Point2& size) const;           // 0x9b9ce0
    draw::Point2 Project(gpg::Vector3) const;                                  // 0x9b9d10, 0x9ba0a0
    draw::Ray ScreenRay(draw::Point2) const;                                   // 0x9b9dc0
    void SetLOD(float);                                                        // 0x9bb2b0
    double WorldWidth(gpg::Vector3) const;                                     // 0x9bb280
    float Distance() const override { return distance; }                       // 0x9ba570
    float TargetDistance() const { return targetDistance; }                    // 0x9ba580
    void SetTargetDistance(float v) { targetDistance=v; }                      // 0x9ba590
    float MaxDistance(bool full=false,bool ignoreLimit=false) const;           // 0x9bb2e0
    float MapDistance() const { return MaxDistance(true,true); }               // 0x9bb3c0
    float Pitch() const { return pitch; }                                      // 0x9ba5c0
    float Yaw() const { return yaw; }                                          // 0x9ba5b0
    bool Rotated() const { return rotated; }                                   // 0x9ba9e0
    void StartOrbit() { rotated=true; resetting=false; }                        // 0x9ba990
    void SetPitch(float v) { StartOrbit(); pitch=v; }                          // 0x9ba9a0
    void SetYaw(float v) { StartOrbit(); yaw=v; }                              // 0x9ba9c0
    void SetPointer(float x,float y) override;                                 // 0x9bd2c0
    void Zoom(float steps) override;                                           // 0x9bd2e0
    void Adjust(float steps) override;                                         // 0x9ba5d0
    void Translate(float x,float y);                                           // 0x9ba650
    void Pan(float x,float y) override;                                        // 0x9ba750
    void Orbit(float x,float y) override;                                      // 0x9ba880
    void Reset() override;                                                     // 0x9ba9f0
    void SetStickStrength(float v) override { strength=v; }                     // 0x9bb940
    void SetExpanded(bool v) { expanded=v; }                                   // 0x9bb960
    void CapturePointer(bool v) override { if (capture) capture(v); }

    void StopTracking() override;                                             // 0x9ba4b0
    void FocusPosition(gpg::Vector3,float seconds);                            // 0x9bd380
    void FocusEntity(UserEntity*,float seconds) override;                      // 0x9bd6e0
    void FocusSelection(const UserSelection&,bool track,float range,float seconds) override; // 0x9bd790
    void FollowSelection(const UserSelection&,float pitchOffset,float range,   // 0x9bdb90
                         float seconds,float turnSeconds,int bone);
    void FocusBounds(const gpg::AxisAlignedBox&,float seconds) override;       // 0x9bd490
    void MoveTo(gpg::Vector3,float heading,float tilt,float range,float lens,float seconds); // 0x9bdf30
    void MoveToFov(float value,float seconds);                                 // 0x9be0c0
    void MoveToDistance(float value,float seconds);                            // 0x9be110
    void SetOrbitRates(float turnsPerSecond,float distancePerSecond);          // 0x9ba520
    void SetZoomRequest(float value,float steps) { targetDistance=value; lastWheel=steps; } // 0x9be160
    UserEntity* TrackedEntity() const;                                        // 0x9bb250
    void NextEntity();                                                         // 0x9be180

    void ClampFocus();                                                         // 0x9be6c0
    void AlignFocus(const STIMap&);                                            // 0x9bea40
    void UpdateFov();                                                          // 0x9beb30
    void ResetWorld(const STIMap&);                                           // 0x9bce90
    void Advance(const STIMap&,float fraction,float elapsed);
    void AdvanceTarget(float fraction,float elapsed);                         // 0x9be3c0
    void AdvanceTransition(float fraction);                                   // 0x9bf350
    void AdvanceMouse(const STIMap&,float elapsed);                            // 0x9bec00
    bool IsNISMode() const;                                                    // 0x9baab0
    void RefreshView(std::optional<bool> cinematic={},SharedRandom* random=nullptr); // 0x9bfb70
    const gpg::Vector3& Focus() const { return focus; }                       // 0x9ba550
    void SetFov(float value) { fov=value; }
    void SetAngles(float heading,float tilt) { yaw=heading; pitch=tilt; }
    float Fov() const { return fov; }
    float EyeRange() const { return eyeRange; }                              // 0x9ba560

    CameraSettings settings;
    gpg::Rect2i playable;
    bool controller=false,defeated=false;
    std::function<void(bool)> capture;
    float distance=0;
    draw::Point2 pointer{};
    float lastWheel=0,strength=0;
    bool resetting=false;
    int mode=0;
    gpg::Vector3 goal{};
    bool lockFov=false,lockFocus=false;
    bool singlePrecisionZoom=false;
    float targetYaw=0,targetPitch=0;
    CameraShakeState shake;
private:
    friend struct CameraDefaults;
    friend void FocusWorldCamera(CameraImpl&,const STIMap&,draw::Point2,draw::Point2,
                                     const gpg::Vector3*,float);
    void NotifyTracking(bool value);
    void BeginMotion(float seconds,float rotationSeconds=0);                    // 0x9bb4b0
    void InitTangents();                                                       // 0x9bda90
    void SnapFocus(bool clamp);
    draw::Pose SubjectPose(const UserEntity&,float fraction,int bone) const;
    bool SetSubjects(const UserSelection&);
    void FaceSubject(draw::Rotation);
    void UpdateHeading(float fraction);
    float ZoomFraction() const;
    void AdvanceReticle();                                                     // 0x9c0d00
    gpg::Vector3 focus{};
    float fov=0,eyeRange=0;
    int mapWidth,mapHeight;
    draw::Camera mCamera,mOther;
    float aspect=1,targetDistance=0,pitch=0,yaw=0;
    bool rotated=false,expanded=false;
public:
    CameraTracking tracking{*this};
    bool joyStickDead=false,reticleDrift=false;                                // +0xb8c, +0xc01
    void InstallClocks(GameTimeSource::Sample);
    double MotionTime() const;
    int gameClock=0;                                                           // +0xc3c
    bool orthographic=false,destroyed=false;                                   // +0xb54, +0x10e4
    std::unique_ptr<ITimeSource> clocks[2];                                    // +0xc40, +0xc44
private:
    friend class CameraList;
    CameraList* owner=nullptr;
public:
    CameraControls controls;
    CameraInput input;
    CameraPad pad;
    void Scroll(draw::Point2 delta,bool keyboard);                             // 0x9bac10
    void SetZoomScale(float scale) { pad.zoomScale=scale; }                   // 0x9ba0c0
    void MarkDestroyed() { destroyed=true; }                                   // 0x9ba0d0
    bool IsDestroyed() const { return destroyed; }                             // 0x9ba0e0
    bool MouseMode() const { return pad.mouseMode; }                           // 0x9bb180
    void SetMouseMode(bool enabled) { pad.mouseMode=enabled; }                 // 0x9bb190
};
} // namespace Moho
