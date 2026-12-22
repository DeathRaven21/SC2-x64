#pragma once
#include "CameraVector.h"
#include "D3DDevice.h"
#include "SceneView.h"
#include "ShaderConstants.h"
#include "ViewportIndicators.h"
#include "ViewportList.h"
#include <algorithm>

namespace Moho::draw {

// Parameters common to both the main camera and the map renderer.
// Invoke the center query after the light parameters, as in 0xa02036.
template<class Host,class Map,class Center>
void ApplyWorldLighting(Host& host,const Map& map,Center center) {
    using S=ShaderSemantic;
    if (SceneRenderSettings::debugShadowColor) {
        const auto color=SceneRenderSettings::shadowColor;
        auto channel=[&](int shift) { return float((color>>shift)&255)*.003921f; };
        host.Set(S::ShadowColor,gpg::Vector4{channel(16),channel(8),channel(0),channel(24)});
    } else host.Set(S::ShadowColor,map.ShadowColor());
    host.Set(S::SunDirection,map.SunDirection());
    host.Set(S::SunColor,map.SunColor());
    host.Set(S::PointCloudPos,map.PointCloudPos());
    host.Set(S::PointCloudScale,map.PointCloudScale());
    float light=map.Parameter1D0();
    host.Set(S::PointCloudLightAmount,gpg::Vector3{light,light,light});
    host.Set(S::MapCenter,center());
    host.Set(S::WindDirection,map.WindDirection());
}

struct SceneHead {
    SceneView view{0,{0,0}};
    gpg::Vector3 sun{};
    static gpg::Vector3 HeightBand(float high,float low,float fade) {
        float middle=low+(high-low)*.5f;
        return {middle,high-middle-fade,1.f/fade};
    }

    // 0xa01d30. The refresh of quality defines precedes even a disabled
    // frame. Only the first list entry can pass the secondary-view filter.
    template<class Host>
    void Submit(Host& host,unsigned head,const ViewportList::List& views,int row,int column) {
        using D=CD3DDevice;
        using S=SceneRenderSettings;
        using Snap=ScreenSnapSettings;
        host.Atlas(true);
        D::graphicsFidelity=std::max(0,std::min(D::graphicsFidelity,D::graphicsFidelitySupported));
        D::waterFidelity=std::max(0,std::min(D::waterFidelity,D::waterFidelitySupported));
        host.WaterQuality(D::waterFidelity);
        view.head=head;
        if (S::renderNothing) return;
        if (S::ui) host.StartUI(head);
        host.Wireframe(S::showWireframe);
        host.Begin();
        if (S::oblivion || views.empty()) host.Clear(head);
        if (S::ranges) host.RefreshRanges();
        const auto* map=host.World();
        sun=map?map->SunDirection():gpg::Vector3{.577f,.577f,.577f};
        if (!S::oblivion) {
            if (map) {
                ApplyWorldLighting(host,*map,[&] {
                    auto bounds=map->Map().Bounds();
                    return (bounds.low+bounds.high)*.5f;
                });
                host.Set(ShaderSemantic::FogOfWarHeightValues,host.FogHeight());
                host.Set(ShaderSemantic::IntelHeightValues,host.IntelHeight());
            }
            auto display=host.HeadSize(head);
            host.ScreenOffset(.5f/display.width,.5f/display.height);
            for (auto& entry:views) {
                auto& viewport=*entry.view;
                Camera snapshot=viewport.Projection();
                LoadCameraFields(snapshot);
                if (Snap::snap) host.Tile(snapshot,row,column);
                if (viewport.SkipWorld() || unsigned(entry.head)!=head ||
                    (S::hideSecondary && &entry!=&views.front()) || viewport.SuppressLabels()) continue;

                host.Atlas(false);
                host.Current(&viewport,&snapshot);
                view.Select(head,host.HeadSize(head),&snapshot);
                host.DrawView(viewport,view,sun);
                host.Current(nullptr,nullptr);
                view.camera=nullptr;
            }
        }
        view.Select(head,host.HeadSize(head),nullptr);
        host.Atlas(true);
        if (!Snap::snap) {
            if (S::ui) host.FinishUI(head);
            host.Hud(head,view.display);
        }
        host.End();
        host.Reset();
        host.Dump();
    }
};
} // namespace Moho::draw
