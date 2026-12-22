#pragma once
#include "Camera.h"
#include "IndicatorConsole.h"
#include <cstdint>

namespace Moho {
class CameraImpl;
class UserFrameReceiver;
namespace draw {

// A batch belongs to the target for the entire call, including the order
// overlay. The opaque context is passed through unchanged to that last pass.
struct IndicatorLayers {
    virtual ~IndicatorLayers()=default;
    virtual void Resources(UserFrameReceiver&,const Camera&)=0;
    virtual void Icons(UserFrameReceiver&,const CameraImpl&,float fraction)=0;
    virtual void Bars(UserFrameReceiver&,const CameraImpl&,float fraction,bool suppressLabels)=0;
    virtual void Projectiles(UserFrameReceiver&,const CameraImpl&,float fraction,float elapsed)=0;
    virtual void ProjectileArcs(UserFrameReceiver&,const Camera&,float fraction)=0;
    virtual void Economy(const CameraImpl&,float fraction)=0;
    virtual void SelectionMeshes(const CameraImpl&,float fraction)=0;
    virtual void CullVolume(const CameraImpl&)=0;
    virtual void InterpolatedSphere(const CameraImpl&)=0;
    virtual void RenderSpatialDB(const CameraImpl&)=0;
    virtual void SessionSpatialDB(UserFrameReceiver&,const CameraImpl&)=0;
    virtual void Orders(std::uintptr_t context,float fraction,float elapsed)=0;
};

// The CUIWorldView viewport subobject starts at +0x158. The camera and live
// frame receiver are borrowed. A layer may change the active view.
struct ViewportIndicators {
    CameraImpl* camera=nullptr;                                                 // +0x04
    UserFrameReceiver* frame=nullptr;                                           // +0x678
    bool secondary=false;                                                       // +0x18
    bool drawResources=true;                                                    // +0x19
    bool rotated=false;                                                         // +0x6fe

    virtual ~ViewportIndicators()=default;
    virtual const Camera& Projection() const;                                    // 0xc20300
    CameraImpl& CurrentCamera() const { return *camera; }                        // 0xc20310
    const gpg::Vector3& Focus() const;                                           // 0xc20320
    float Distance() const;                                                      // 0xc20330
    float MaxDistance() const;                                                   // 0xc20340
    float EyeRange() const;                                                      // 0xc20350
    bool SkipWorld() const { return false; }                                    // 0xc1d040
    virtual bool SuppressLabels() const { return secondary; }                    // 0xc1d230

    void Draw(IndicatorLayers&,std::uintptr_t context,float fraction,float elapsed,
              const IndicatorSettings& settings=defaultIndicators) const;         // 0xc205a0
};
} // namespace draw
} // namespace Moho
