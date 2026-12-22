#pragma once
#include "RenderViewport.h"
#include "SceneHead.h"
#include "SceneHud.h"
#include "SelectionPass.h"

struct lua_State;
namespace Moho {
class CommandFeedback;
class CWldTerrainRes;
struct RangeOverlaySession;
struct RangeView;
struct ResourceFactoryHost;
class TerrainMesh;
struct TerrainRenderData;
class UserFrameReceiver;

namespace draw {
class GroundDecals;
class GroundDecalAtlas;
class SceneEffects;
class SceneLights;
class ScenePostProcess;
class SceneShadows;
class SceneWater;
class VisionPass;

// The map, render resources and script objects stay with their owners.
// A display head borrows them only while the player is presenting a frame.
struct SceneEnvironment {
    const CWldTerrainRes& terrain;
    TerrainMesh& mesh;
    TerrainRenderData& data;
    SkyDome& sky;
    UnitScene& units;
    ResourceFactoryHost& resources;
    ScenePostProcess& post;
    VisionPass& vision;
    GroundDecals* decals=nullptr;
    GroundDecalAtlas* atlas=nullptr;
    SceneLights* lights=nullptr;
    SceneShadows* shadows=nullptr;
    SceneWater* reflections=nullptr;
    SceneEffects* effects=nullptr;
    RenderViewportHost::Decals* decalTargets=nullptr;
};

struct ScenePlayer {
    UserFrameReceiver& frame;
    RangeView& ranges;
    RangeOverlaySession& filters;
    SelectionPass* selection=nullptr;
    SelectionTarget* selectionTarget=nullptr;
    CommandFeedback* feedback=nullptr;
    IndicatorLayers* indicators=nullptr;
    SelectionPass defaultSelection;
    SelectionPass& Selection() { return selection ? *selection : defaultSelection; }
};

// The window can exist before a world or a session. Any of the UI callbacks
// can detach those objects. Resolve the current pointers at each view.
struct SceneRenderer : RenderViewportHost {
    SceneEnvironment* environment=nullptr;
    ScenePlayer* player=nullptr;
    lua_State* state=nullptr;
    SceneHud hud;
    SceneHead head;
    std::function<void(ViewportIndicators&)> update,prepare;
    std::function<void(unsigned)> beginUI;
    std::function<void(unsigned,PrimBatcher&)> finishUI;
    std::function<void(unsigned,unsigned,unsigned)> resize;
    std::function<void(WRenViewport&)> miniMap;
    std::unique_ptr<WRenViewport> viewport;

    World GetWorld() const override;
    bool HasUI() const override { return hud.maui!=nullptr; }
    void SetFrameSize(unsigned h,unsigned w,unsigned height) override {
        if (resize) resize(h,w,height);
    }
    void UpdateView(ViewportIndicators& view) override { if (update) update(view); }
    void PrepareView(ViewportIndicators& view) override { if (prepare) prepare(view); }
    void DrawMiniMap(WRenViewport& window) override { if (miniMap) miniMap(window); }
    void Capture(int row,int column,bool preview,std::shared_ptr<ID3DRenderTarget>) override;
    void DrawHead(unsigned,const ViewportList::List&,int row,int column) override;
    bool Good() const { return good; }
private:
    struct Submission;
    bool good=true;
};
} // namespace draw
} // namespace Moho
