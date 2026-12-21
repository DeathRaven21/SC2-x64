#include "SelectionBrackets.h"
#include "Camera.h"
#include "EntityBlueprint.h"
#include "LuaVectorMath.h"
#include "PrimitiveBatch.h"
#include <cmath>

namespace Moho::draw {
void EmitSelectionBrackets(PrimitiveBatch& batch,const Camera& camera,const RenderSelectParams& params,
                           const SelectionModel& model,float fraction,float scale) {
    const auto& bp=model.blueprint;
    const auto& data=model.data;
    auto box=model.pose.Model(data,fraction,&model.mesh);
    if (params.circular) {
        const auto turn=AxisAngle({0,1,0},params.rotateSpeed*fraction);
        box.axis[0]=turn.Rotate({1,0,0});
        box.axis[2]=turn.Rotate({0,0,1});
    }

    float x=params.sizeFudge*box.extent.x,z=params.sizeFudge*box.extent.z;
    gpg::Vector3 offset{};
    if (model.unit) {
        if (bp.mSelectionSizeX>0) x=bp.mSelectionSizeX*params.unitScale;
        if (bp.mSelectionSizeZ>0) z=bp.mSelectionSizeZ*params.unitScale;
        if (bp.mSelectionCenterOffsetX || bp.mSelectionCenterOffsetY || bp.mSelectionCenterOffsetZ) {
            const auto axes=RotationAxes(model.pose.Interpolate(data,fraction).rotation);
            offset=axes.row[0]*bp.mSelectionCenterOffsetX + axes.row[1]*bp.mSelectionCenterOffsetY
                 + axes.row[2]*bp.mSelectionCenterOffsetZ;
        }
    }
    const float radius=z>x ? z : x;
    float weight=std::fabs(bp.mSelectionThickness)<.00001f ? params.bracketSize : bp.mSelectionThickness;
    const auto& p=data.mTransform28.position;
    const auto& k=camera.pixel;
    const float pixel=k.z*p.z+k.y*p.y+k.x*p.x+k.w;
    if (radius*weight/pixel<params.minPixels) weight=pixel*params.minPixels/radius;

    // Keep the bracket thickness fixed when the highlight expands the box.
    box.extent={x*scale,0,z*scale};
    box.center.y=model.pose.Interpolate(data,fraction).position.y+params.heightFudge;
    box.center=box.center+offset;
    const auto corners=Corners(box);
    const auto color=params.color;
    if (params.circular) {
        batch.DrawQuad({corners[0],color,{0,0}},{corners[1],color,{1,0}},
                       {corners[5],color,{1,1}},{corners[4],color,{0,1}});
        return;
    }
    const auto& rotation=data.mTransform28.rotation;
    const float high=radius*weight,low=radius*(-weight),middle=radius*0.f;
    const auto a=rotation.Rotate({low,middle,low});
    const auto b=rotation.Rotate({high,middle,low});
    const auto c=rotation.Rotate({high,middle,high});
    const auto d=rotation.Rotate({low,middle,high});
    auto quadrant=[&](gpg::Vector3 center,float u,float v) {
        batch.DrawQuad({center+a,color,{u,v}},{center+b,color,{u+.5f,v}},
                       {center+c,color,{u+.5f,v+.5f}},{center+d,color,{u,v+.5f}});
    };
    quadrant(corners[0],0,0);
    quadrant(corners[1],.5f,0);
    quadrant(corners[5],.5f,.5f);
    quadrant(corners[4],0,.5f);
}
} // namespace Moho::draw