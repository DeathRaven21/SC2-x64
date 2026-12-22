#pragma once
#include "SceneEffects.h"
#include "SceneRender.h"
#include "WindowHost.h"

namespace Moho {
class WRenViewport;
namespace draw {
class UnitScene;
struct TerrainTargets;

// A player camera rectangle can cover only part of its display head.
// Intervening render passes use a different viewport and must restore it.
struct SceneView {
    unsigned head=0;
    WindowSize display{};
    const Camera* camera=nullptr;
    gpg::gal::Viewport region{};

    void Select(unsigned index,WindowSize size,const Camera* current) {          // 0xa018e0
        head=index;
        display=size;
        camera=current;
        region=EffectView::Viewport(camera,size.width,size.height);
    }

    template<class Host> void Restore(Host& host) const {                        // 0xa00840
        host.SetViewport(region);
    }
    template<class Host> void DrawSky(Host& host) const {                        // 0xa00d70
        Restore(host);
        if (camera) host.Sky(*camera);
    }
    template<class Host> void DrawUnits(Host& host,bool water,bool blended) const { // 0xa00dd0
        auto* current=camera;
        Restore(host);
        if (SceneRenderSettings::showSkeletons)
            host.Bones(SceneRenderSettings::showBoneNames);
        else if (current) host.Units(*current,water,blended?2u:1u,3u);
    }
    template<class Host> static void Diagnostics(Host& host) {                  // 0xa00e70
        using S=SceneRenderSettings;
        if (S::showBoneBounds) host.Bounds();
        if (S::showAnimInfo) host.Animations();
        if (S::showUserThreadAnimInfo) host.AnimationList();
        if (S::showSoundInfo) host.Sounds();
        if (S::showEntityRoot) host.Axes();
    }
};

struct SceneLayers {
    WRenViewport& viewport;
    UnitScene& units;
    const TerrainTargets& targets;
    void SetViewport(const gpg::gal::Viewport&);
    void Sky(const Camera&);
    void Units(const Camera&,bool water,unsigned layers,unsigned waterMask);
    void Bones(bool names);
    void Bounds();
    void Animations();
    void AnimationList();
    void Sounds();
    void Axes();
};
} // namespace draw
} // namespace Moho
