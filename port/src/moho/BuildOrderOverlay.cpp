#include "BuildOrderOverlay.h"
#include "Camera.h"
#include "QuadPrimitives.h"
#include "STIMap.h"
#include "UnitBlueprint.h"

namespace Moho::draw {
void DrawBuildFootprint(PrimitiveBatch& batch,const Camera& camera,const RUnitBlueprint& bp,
                        gpg::Vector3 point,std::uint32_t color,const HeightField* terrain,
                        const STIMap& map,float minimumPixels) {
    const auto bounds=bp.SkirtBounds({point.x,point.z});
    const float water=map.WaterElevation();
    float height=point.y;
    if (terrain) {
        height=terrain->Sample(point.x,point.z)+.1f;
        if (point.y>height) height=point.y;
        if (water>height) height=water;
    }
    // The width calculation uses the unsnapped center and the adjusted height.
    // The skirt, including asymmetric offsets, determines the actual corners.
    const auto& p=camera.pixel;
    const float scale=((p.z*point.z+p.y*height)+p.x*point.x)+p.w;
    float pixels=.25f/scale;
    if (minimumPixels>pixels) pixels=minimumPixels;
    DrawQuadBorder(batch,{bounds.x0,height,bounds.y0},{bounds.x1-bounds.x0,0,0},
                   {0,0,bounds.y1-bounds.y0},color,scale*pixels,terrain,
                   water,bp.mPhysics.mMaxGroundVariation);
}

unsigned DrawBuildOrders(BuildOrderTarget& target,const Camera& camera,
                         const UserCommandDB& commands,const UserEntityMap& entities,
                         const STIMap& map,float minimumPixels) {
    auto& batch=target.Queue();
    target.Select("TAlphaBlendLinearSampleNoDepth");
    batch.SetTransforms(camera.matrices.view,camera.matrices.projection);
    target.White();
    unsigned count=0;
    for (const auto& entry:commands.mCommands) {
        const auto& cmd=entry.second;
        if (cmd.Type()!=UNITCOMMAND_BuildMobile) continue;
        auto* bp=dynamic_cast<const RUnitBlueprint*>(cmd.mConstant.mBlueprint);
        if (!bp) continue;
        const auto point=cmd.Target(entities).Position();
        DrawBuildFootprint(batch,camera,*bp,point,0xc00080ff,nullptr,map,minimumPixels);
        ++count;
    }
    batch.Flush();
    return count;
}
} // namespace Moho::draw
