#include "SceneView.h"
#include "D3DDevice.h"
#include "RenderViewport.h"
#include "SkyDome.h"
#include "SoundManager.h"
#include "UnitDiagnostics.h"
#include "UnitScene.h"

namespace Moho::draw {
void SceneLayers::SetViewport(const gpg::gal::Viewport& v) {
    viewport.host.Device().SetViewport({v.x,v.y},{v.width,v.height},v.minDepth,v.maxDepth);
}
void SceneLayers::Sky(const Camera& camera) {
    auto& host=viewport.host;
    if (auto* sky=host.GetWorld().sky)
        sky->Draw(host.Renderer(),host.Shaders(),host.Resources(),camera);
}
void SceneLayers::Units(const Camera& camera,bool water,unsigned layers,unsigned waterMask) {
    units.DrawLayer(camera,targets,water,layers,waterMask);
}
void SceneLayers::Bones(bool names) { DrawModelBones(units.Queue(),viewport.debug,names); }
void SceneLayers::Bounds() { DrawBoneBounds(units.Queue(),viewport.debug); }
void SceneLayers::Animations() { DrawAnimationLabels(units.Queue(),viewport.debug); }
void SceneLayers::AnimationList() { DrawAnimationList(units.Queue(),viewport.debug); }
void SceneLayers::Axes() { DrawModelAxes(units.Queue(),viewport.debug); }
void SceneLayers::Sounds() {
    std::vector<SoundLabel> labels;
    SoundManager::Get().AppendLabels(labels);
    for (auto& label:labels)
        viewport.debug.labels.push_back({label.position,std::move(label.text),label.lifetime,
                                         unsigned(label.color)});
}
} // namespace Moho::draw
