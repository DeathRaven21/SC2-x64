#pragma once
#include "ViewportIndicators.h"
#include "DrawBounds.h"
#include "SpatialTree.h"
#include "gpg/fastvector.h"

namespace Moho {
class CameraUpdate;
class PrimBatcher;
namespace draw {

struct IndicatorWires {
    // 0xa08d20 and 0xa092d0. Keep both camera snapshots separate because
    // a preceding layer can change the active camera or frame.
    template<class Layers,class View>
    static void CameraLayers(Layers& layers,const View* camera,float fraction,const IndicatorSettings& flags) {
        if (flags.selectionMeshes) layers.SelectionMeshes(*camera,fraction);
        if (flags.cullVolume) layers.CullVolume(*camera);
        if (flags.interpolatedSphere) layers.InterpolatedSphere(*camera);
    }
    template<class Layers,class View,class Session>
    static void SpatialLayers(Layers& layers,const View* camera,Session* session,const IndicatorSettings& flags) {
        if (flags.renderSpatialDB) layers.RenderSpatialDB(*camera);
        if (flags.sessionSpatialDB) layers.SessionSpatialDB(*session,*camera);
    }

    template<class Batch>
    static void Begin(Batch& batch,const Camera& camera) {
        batch.Select("TAlphaBlendLinearSample");
        batch.Solid(~0u);
        batch.SetView(camera.matrices.view);
        batch.SetProjection(camera.matrices.projection);
    }

    template<class Batch,class Units>
    static void Selection(Batch& batch,const Camera& camera,const Units& visible,float fraction) {
        Begin(batch,camera);
        for (const auto& link:visible) {                                       // 0xa086c0
            auto* unit=link.Get();
            if (!unit) continue;
            Box3f box;
            gpg::Vector3 p;
            if (!batch.Selection(*unit,fraction,box,p)) continue;
            const auto& pixel=camera.pixel;
            // Expand by four screen pixels at the interpolated position.
            const float amount=(((pixel.z*p.z+pixel.y*p.y)+pixel.x*p.x)+pixel.w)*4.f;
            for (int i=0;i<3;++i) box.extent[i]+=amount;
            batch.Box(box,0xff00ff00);
        }
        batch.Flush();
    }

    template<class Batch>
    static void Models(Batch& batch,const Camera& camera,bool spheres) {
        Begin(batch,camera);
        gpg::fastvector_n<void*,20> hits;
        batch.RenderTree().Query(0xf00,camera.world,hits);
        for (auto* object:hits) {
            auto bounds=batch.Bounds(object);
            if (spheres) batch.Sphere(bounds.box.center,bounds.radius);         // 0xa08b00
            else batch.Box(bounds.box,0xff22aaaa);                              // 0xa08910
        }
        batch.Flush();
    }

    template<class Batch>
    static void Spatial(Batch& batch,const Camera& camera,const SpatialTree* session) {
        Begin(batch,camera);
        gpg::fastvector_n<gpg::AxisAlignedBox,20> boxes;
        (session?*session:batch.RenderTree()).DebugBounds(boxes);
        for (auto& box:boxes) {
            Box3f wire{(box.low+box.high)*.5f,{{1,0,0},{0,1,0},{0,0,1}},(box.high-box.low)*.5f};
            batch.Box(wire,session?0xff0000ff:0xffff0000);                      // 0xa09020, 0xa08d70
        }
        batch.Flush();
    }
};

// Common implementation for a viewport's five diagnostic layers. The UI
// implements the other IndicatorLayers methods on its own batch.
class WireIndicatorLayers : public IndicatorLayers {
    PrimBatcher& batch;
    UserFrameReceiver& frame;
    const CameraUpdate& visibility;
public:
    WireIndicatorLayers(PrimBatcher& b,UserFrameReceiver& f,const CameraUpdate& visible)
        : batch(b),frame(f),visibility(visible) {}
    void SelectionMeshes(const CameraImpl&,float fraction) override;
    void CullVolume(const CameraImpl&) override;
    void InterpolatedSphere(const CameraImpl&) override;
    void RenderSpatialDB(const CameraImpl&) override;
    void SessionSpatialDB(UserFrameReceiver&,const CameraImpl&) override;
};
} // namespace draw
} // namespace Moho
