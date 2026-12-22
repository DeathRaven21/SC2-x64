#include "ViewportIndicators.h"
#include "CameraImpl.h"
#include "IndicatorWires.h"

namespace Moho::draw {
const Camera& ViewportIndicators::Projection() const { return camera->View(); }
const gpg::Vector3& ViewportIndicators::Focus() const { return camera->Focus(); }
float ViewportIndicators::Distance() const { return camera->Distance(); }
float ViewportIndicators::MaxDistance() const { return camera->MaxDistance(false,false); }
float ViewportIndicators::EyeRange() const { return camera->EyeRange(); }

void ViewportIndicators::Draw(IndicatorLayers& layers,std::uintptr_t context,float fraction,
                              float elapsed,const IndicatorSettings& flags) const {
    if ((!rotated && !flags.freeCamera) || flags.renderIconOverlays) {
        if (drawResources) {
            const auto& projection=Projection();
            layers.Resources(*frame,projection);
        }
        // Both passes read the label policy after retaining their camera.
        // The first query's result is discarded at 0xc205f5.
        auto* active=camera;
        SuppressLabels();
        layers.Icons(*frame,*active,fraction);
        active=camera;
        const bool suppress=SuppressLabels();
        layers.Bars(*frame,*active,fraction,suppress);
    }

    layers.Projectiles(*frame,*camera,fraction,elapsed);
    const auto& projection=Projection();
    layers.ProjectileArcs(*frame,projection,fraction);
    Projection();
    layers.Economy(*camera,fraction);

    IndicatorWires::CameraLayers(layers,camera,fraction,flags);
    IndicatorWires::SpatialLayers(layers,camera,frame,flags);
    layers.Orders(context,fraction,elapsed);
}
} // namespace Moho::draw
