#include "TerrainFrame.h"
#include "DrawMath.h"
#include "ShaderPrograms.h"

namespace Moho::draw {
void TerrainFrame::Apply(ShaderPrograms& library,const CWldTerrainRes& map,const Camera& camera) const {
    auto* device=ShaderConstants::Device();
    const auto& constants=library.Constants();
    using S=ShaderSemantic;
    auto v3=[&](S name,gpg::Vector3 value) {
        constants.SetVector3(device,constants[name],value);
    };
    auto v4=[&](S name,gpg::Vector4 value) {
        constants.SetVector(device,constants[name],value);
    };
    v4(S::ShadowColor,map.ShadowColor());
    v3(S::SunDirection,map.SunDirection());
    v4(S::SunColor,map.SunColor());
    v3(S::PointCloudPos,map.PointCloudPos());
    v3(S::PointCloudScale,map.PointCloudScale());
    float light=map.Parameter1D0();
    v3(S::PointCloudLightAmount,{light,light,light});
    v3(S::MapCenter,center);
    v3(S::WindDirection,map.WindDirection());
    constants.SetVector2(device,constants[S::ScreenTexOffset],.5f/width,.5f/height);
    const auto& inverse=camera.inverseView.row;
    for (unsigned i=0;i<2;++i) {
        auto& r=inverse[i];
        v4(i?S::TransposeViewY:S::TransposeViewX,{r[0],r[1],r[2],r[3]});
    }
    library.SetViewProjection(camera.matrices.viewProjection);
    v3(S::ViewPosition,{inverse[3][0],inverse[3][1],inverse[3][2]});
    gpg::Vector3 direction{-inverse[2][0],-inverse[2][1],-inverse[2][2]};
    Normalize(direction);
    v3(S::ViewDirection,direction);
    library.SetTime(time);

    // Interpolate overhead and horizontal fog using the normalized view Y.
    auto fog=[&](unsigned i) {
        auto a=map.ParametersA()[i],b=map.ParametersB()[i];
        return a+(b-a)*(1.f+direction.y);
    };
    v3(S::FogAmounts,{fog(4),fog(5),fog(6)});
    float nearFog=focusDistance+fog(7),farFog=focusDistance+fog(8);
    v3(S::FogDistances,{nearFog,1.f/nearFog,1.f/(farFog-nearFog)});
    v4(S::FogColor,{fog(0),fog(1),fog(2),fog(3)});
    // Fog is projected in map space. ScreenTexOffset above is in pixels.
    v4(S::FogIntel,{1.f/map.Map().Width(),1.f/map.Map().Height(),fogWidth,intelWeight});
    for (unsigned i=0;i<6;++i) v3(S(unsigned(S::WaterDiffuse1Movement)+i),map.WaterMovement(i));
    v4(S::WaterColor,map.WaterColor());
    v4(S::WaterScales,map.WaterScales());
    v4(S::WaterLighting,map.WaterLighting());
    v4(S::WaterDepth,map.WaterDepth());
    v3(S::WaterWhiteCap,map.WaterWhiteCap());
    v4(S::WaterWaves,map.WaterWaves());
}
} // namespace Moho::draw
