#pragma once
#include "BloomPass.h"
#include "SceneHead.h"

namespace Moho::draw {

// One invocation per camera accepted by the display-head loop. The
// projection is a snapshot. Camera queries and the user session stay live.
struct SceneWorld {
    using S=ShaderSemantic;
    using Settings=SceneRenderSettings;
    using Clock=SceneFrameTime;
    static float Time() { return (float(Clock::tick)+Clock::fraction)*.1f; }

    template<class Host,class Map>
    static void CameraConstants(Host& host,const Map& map,const Camera& camera) {
        auto& r=camera.inverseView.row;
        host.Set(S::TransposeViewX,gpg::Vector4{r[0][0],r[0][1],r[0][2],r[0][3]});
        host.Set(S::TransposeViewY,gpg::Vector4{r[1][0],r[1][1],r[1][2],r[1][3]});
        host.ViewProjection(camera.matrices.viewProjection);
        host.Set(S::ViewPosition,gpg::Vector3{r[3][0],r[3][1],r[3][2]});
        gpg::Vector3 direction{-r[2][0],-r[2][1],-r[2][2]};
        Normalize(direction);
        host.Set(S::ViewDirection,direction);
        host.SetTime(Time());

        const auto& a=map.ParametersA();
        const auto& b=map.ParametersB();
        auto fog=[&](unsigned i) { return a[i]+(b[i]-a[i])*(1.f+direction.y); };
        host.Set(S::FogAmounts,gpg::Vector3{fog(4),fog(5),fog(6)});
        // The near distance is spilled to float before the second x87 sum.
        float nearFog=host.EyeRange()+fog(7);
        long double farFog=static_cast<long double>(host.EyeRange())+fog(8);
        host.Set(S::FogDistances,gpg::Vector3{nearFog,1.f/nearFog,float(1.L/(farFog-nearFog))});
        host.Set(S::FogColor,gpg::Vector4{fog(0),fog(1),fog(2),fog(3)});

        float range=-ProjectPoint(camera.inverseProjection,{0,0,1}).z;
        auto focus=host.Focus();
        if (Settings::depthOfFieldOverride) {
            const auto& p=Settings::depthValues;
            focus={p[0],p[1],p[2],p[3],p[4],p[5],p[6],true};
        }
        focus.Apply(host,host.EyeRange(),range);
    }

    template<class Host,class Map>
    static void WaterConstants(Host& host,const Map& map) {
        for (unsigned i=0;i<6;++i) host.Set(S(unsigned(S::WaterDiffuse1Movement)+i),map.WaterMovement(i));
        host.Set(S::WaterColor,map.WaterColor());
        host.Set(S::WaterScales,map.WaterScales());
        host.Set(S::WaterLighting,map.WaterLighting());
        host.Set(S::WaterDepth,map.WaterDepth());
        host.Set(S::WaterWhiteCap,map.WaterWhiteCap());
        host.Set(S::WaterWaves,map.WaterWaves());
    }

    template<class Host,class Map>
    static void Draw(Host& host,const Map& map,const SceneView& view,const gpg::Vector3& sun,
                     int waterQuality) {
        const auto& camera=*view.camera;
        CameraConstants(host,map,camera);
        host.Mask(0x20,0x60);
        host.Lights(camera);
        host.Models(camera);
        const float invWidth=1.f/float(unsigned(map.Map().Width()));
        const float invHeight=1.f/float(unsigned(map.Map().Height()));
        host.Set(S::FogIntel,gpg::Vector4{invWidth,invHeight,Settings::fogOfWarFeather,0});
        if (host.PrepareShadows(sun,map.ParameterC4())) {
            bool clip=map.Map().HasWater() && Settings::water;
            if (clip) host.WaterPlane(map.Map().WaterElevation(),true);
            host.Shadows(clip);
        }
        auto bounds=map.Map().Bounds();
        bool reflect=false;
        bool water=host.Cull(camera,(bounds.low+bounds.high)*.5f,reflect) &&
                   map.Map().HasWater() && Settings::water;
        reflect&=map.Flag(2) || map.Flag(1) || map.Flag(0);
        if (water && reflect) {
            host.WaterPlane(map.Map().WaterElevation(),false);
            if (waterQuality>1) host.Reflect(camera);
        }

        bool visible=Settings::fogOfWar && host.Session() && host.LocalArmy()!=-1 &&
                     (!Settings::fogOverride || Settings::fogEnabled);
        if (visible) host.Visibility();
        bool depth=(host.Focus().enabled || Settings::depthOfFieldOverride) && Settings::depthOfField;
        bool decals=host.Depth(camera,water,visible,depth);

        float feather=Settings::intelFeather;
        float distance=host.Distance();
        long double zoom=static_cast<long double>(distance)/host.MaxDistance();
        long double nearAmount=Settings::intelNearZoomAmount;
        float weight=float(nearAmount+(Settings::intelFarZoomAmount-nearAmount)*zoom);
        host.Set(S::FogIntel,gpg::Vector4{invWidth,invHeight,feather,weight});
        bool ranges=host.Session() && Settings::ranges && Settings::ui;
        if (ranges) host.Ranges();
        bool shared=host.IsHeadDepth(view.head);
        if (shared) decals=host.Decals(camera,view.head);
        host.Output(view.head);
        host.ClearScene(!shared,Settings::clearColor);
        if (!shared && Settings::terrain) host.TerrainZ(camera);
        if (Settings::terrain) host.Terrain(camera,decals,ranges);
        if (Settings::skyDome) host.Sky(view);
        host.Units(view,water,false);
        host.Effects(camera,true);
        host.Mask(0x10,0x70);
        if (Settings::terrain) host.BlendedTerrain(camera);
        if (water) {
            host.Capture();
            WaterConstants(host,map);
            host.WaterSurface(camera,reflect,ranges);
        }
        host.Mask(0x20,0x60);
        if (host.Session() && Settings::ui) {
            host.Selection(camera);
            host.Feedback();
        }
        host.SetTime(Time());
        host.Units(view,water,true);
        host.Effects(camera,false);
        host.Mask(0x10,0x70);
        host.Capture();
        host.Postprocess(visible,host.Focus().enabled || Settings::depthOfFieldOverride);
        host.Mask(0x20,0x60);
        if (Settings::fx && host.HasRefraction()) {
            if (CD3DDevice::graphicsFidelity>=2) {
                host.Capture();
                host.Refract(camera);
            } else host.DiscardRefraction();
        }
        if (Settings::ui && !ScreenSnapSettings::snap)
            host.Indicators(Clock::tick,Clock::fraction,Clock::seconds);
        host.Restore(view);
        if (host.Session()) {
            host.CurrentDebug(view);
            host.PendingDebug(view);
        }
        host.LocalDebug(view);
        host.ClearDebug();
    }
};
} // namespace Moho::draw
