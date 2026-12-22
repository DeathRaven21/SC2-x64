#pragma once
#include "ConsoleVariables.h"
#include "SceneRender.h"

namespace Moho::draw {
class SceneConsole {
public:
    explicit SceneConsole(Console& owner) : registry(owner) {}
private:
    static void ToggleSkeletons(const ConsoleArgs&);                           // 0x9fe5d0
    static void Fog(const ConsoleArgs&);                                       // 0x9fe600
    static void Depth(const ConsoleArgs&);                                     // 0x9fe850
    static void Shadow(const ConsoleArgs&);                                    // 0x9feae0
    Console& registry;
    TConVar<bool> renderSelectedRanges{registry,"range_RenderSelected",     // 0x10888f0
        "",SceneRenderSettings::renderSelectedRanges};
    TConVar<bool> renderHighlightedRanges{registry,"range_RenderHighlighted",// 0x1088930
        "",SceneRenderSettings::renderHighlightedRanges};
    TConVar<bool> renderBuildRanges{registry,"range_RenderBuild",           // 0x1088970
        "",SceneRenderSettings::renderBuildRanges};
    TConVar<bool> rangeFill{registry,"range_Fill",                          // 0x10889b0
        "",SceneRenderSettings::rangeFill};
    TConVar<float> innerThicknessCoeff{registry,"range_InnerThicknessCoeff",// 0x10889f0
        "",SceneRenderSettings::innerThicknessCoeff};
    TConVar<float> outerThicknessCoeff{registry,"range_OuterThicknessCoeff",// 0x1088a30
        "",SceneRenderSettings::outerThicknessCoeff};
    TConVar<float> bandwidthDisplaySeconds{registry,"ren_BandwidthDisplaySeconds",// 0x1088b20
        "Number of seconds of bandwidth data to display.",SceneRenderSettings::bandwidthDisplaySeconds};
    TConVar<float> bandwidthDisplayKernel{registry,"ren_BandwidthDisplayKernel",// 0x1088b60
        "Width of bandwidth filter (in seconds).",SceneRenderSettings::bandwidthDisplayKernel};
    TConVar<bool> colorCorrect{registry,"ren_ColorCorrect",                 // 0x1088bc0
        "Color correction",SceneRenderSettings::colorCorrect};
    TConVar<bool> bloomStar{registry,"ren_BloomStar",                       // 0x1088c00
        "Bloom an additional star pattern overlay",SceneRenderSettings::bloomStar};
    TConVar<bool> renderNothing{registry,"ren_RenderNothing",               // 0x1088d60
        "Render nothing?",SceneRenderSettings::renderNothing};
    TConVar<bool> oblivion{registry,"ren_Oblivion",                         // 0x1088da0
        "",SceneRenderSettings::oblivion};
    TConVar<bool> ui{registry,"ren_Ui",                                     // 0x1088de0
        "Render UI?",SceneRenderSettings::ui};
    TConVar<bool> fx{registry,"ren_Fx",                                     // 0x1088e20
        "Render FX?",SceneRenderSettings::fx};
    TConVar<bool> showWireframe{registry,"ren_ShowWireframe",               // 0x1088e60
        "Variable to track show/hide wireframe rendering.",SceneRenderSettings::showWireframe};
    TConVar<bool> playableBoundary{registry,"ren_PlayableBoundary",         // 0x1088ea0
        "",SceneRenderSettings::playableBoundary};
    TConVar<bool> ranges{registry,"ren_Ranges",                             // 0x1088ee0
        "",SceneRenderSettings::ranges};
    TConVar<bool> distanceFog{registry,"fog_DistanceFog",                   // 0x1088f20
        "Distance fog enabled?",SceneRenderSettings::distanceFog};
    TConVar<bool> bloom{registry,"ren_Bloom",                               // 0x1088f60
        "Render Blooms?",SceneRenderSettings::bloom};
    TConVar<bool> depthOfField{registry,"ren_DepthOfField",                 // 0x1088fa0
        "Depth of field",SceneRenderSettings::depthOfField};
    TConVar<bool> onlyFirstView{registry,"ren_OnlyFirstView",               // 0x1088fe0
        "Render only the first view in the list",SceneRenderSettings::onlyFirstView};
    TConVar<bool> terrainMips{registry,"ren_TerrainMips",                   // 0x1089020
        "Debug render view showing mip texture as diffuse on terrain",SceneRenderSettings::terrainMips};
    TConVar<bool> terrainNormals{registry,"ren_TerrainNormals",             // 0x1089060
        "Debug render view showing normals texture as diffuse on terrain",SceneRenderSettings::terrainNormals};
    TConVar<bool> terrainDynamicLights{registry,"ren_TerrainDynamicLights", // 0x10890a0
        "Toggle rendering of dynamic lights on terrain",SceneRenderSettings::terrainDynamicLights};
    TConVar<bool> terrainDynamicDecals{registry,"ren_TerrainDynamicDecals", // 0x10890e0
        "Toggle rendering of dynamic decals on terrain",SceneRenderSettings::terrainDynamicDecals};
    TConVar<bool> terrain{registry,"ren_Terrain",                           // 0x1089120
        "Toggle rendering of terrain",SceneRenderSettings::terrain};
    TConVar<bool> unitMips{registry,"ren_UnitMips",                         // 0x1089160
        "Debug render view showing mip texture as diffuse on units",SceneRenderSettings::unitMips};
    TConVar<bool> unitNormals{registry,"ren_UnitNormals",                   // 0x10891a0
        "Debug render view showing normals texture as diffuse on units",SceneRenderSettings::unitNormals};
    TConVar<bool> unitLODs{registry,"ren_UnitLODs",                         // 0x10891e0
        "Debug render view showing unit LOD's as solid colors",SceneRenderSettings::unitLODs};
    TConVar<bool> debugShadowColor{registry,"ren_DebugShadowColor",         // 0x1089220
        "Debug the shadow fill color",SceneRenderSettings::debugShadowColor};
    TConVar<unsigned> shadowColor{registry,"ren_ShadowColor",               // 0x1089260
        "Color of the debug shadow fill",SceneRenderSettings::shadowColor};
    TConVar<bool> resolveSceneDepth{registry,"ren_ResolveSceneDepth",       // 0x10892a0
        "Resolve the depth texture from the scene result",SceneRenderSettings::resolveSceneDepth};
    TConVar<bool> water{registry,"ren_Water",                               // 0x10892e0
        "Render water?",SceneRenderSettings::water};
    TConVar<unsigned> clearColor{registry,"ren_ClearColor",                 // 0x1089320
        "Color of the backbuffer clear",SceneRenderSettings::clearColor};
    TConVar<bool> skyDome{registry,"ren_SkyDome",                           // 0x1089360
        "Render sky",SceneRenderSettings::skyDome};
    TConVar<bool> fogOfWar{registry,"ren_FogOfWar",                         // 0x10893a0
        "Render fog of war?",SceneRenderSettings::fogOfWar};
    TConVar<float> fogOfWarFeather{registry,"ren_FogOfWarFeather",          // 0x10893e0
        "Feather distance of the fog of war circles",SceneRenderSettings::fogOfWarFeather};
    TConVar<float> fogOfWarShrink{registry,"ren_FogOfWarShrink",            // 0x1089420
        "Amount of shrinkage applied to the feather distance when drawing fog of war",SceneRenderSettings::fogOfWarShrink};
    TConVar<float> intelFeather{registry,"ren_IntelFeather",                // 0x1089460
        "Feather distance of the intel circles",SceneRenderSettings::intelFeather};
    TConVar<float> intelNearZoomAmount{registry,"ren_IntelNearZoomAmount",  // 0x10894a0
        "Alpha of intel circles at near zoom",SceneRenderSettings::intelNearZoomAmount};
    TConVar<float> intelFarZoomAmount{registry,"ren_IntelFarZoomAmount",    // 0x10894e0
        "Alpha of intel circles at far zoom",SceneRenderSettings::intelFarZoomAmount};
    TConVar<bool> showBoneNames{registry,"ren_ShowBoneNames",               // 0x1089520
        "Show bone names",SceneRenderSettings::showBoneNames};
    TConVar<bool> hideSecondary{registry,"ren_HideSecondary",               // 0x1089560
        "Hide secondary views",SceneRenderSettings::hideSecondary};
    TConVar<bool> mouseAutoFocus{registry,"UI_MouseAutoFocus",              // 0x10895c0
        "Allows dualhead windows to have mouse focus set properly",SceneRenderSettings::mouseAutoFocus};
    TConVar<bool> showControlUnderMouse{registry,"UI_ShowControlUnderMouse",// 0x1089600
        "Highlights the control currently under the mouse",SceneRenderSettings::showControlUnderMouse};
    TConVar<bool> enableHook{registry,"ed_EnableHook",                      // 0x1089640
        "",SceneRenderSettings::enableHook};
    TConVar<bool> showAnimInfo{registry,"ren_ShowAnimInfo",                 // 0x1089680
        "",SceneRenderSettings::showAnimInfo};
    TConVar<bool> showUserThreadAnimInfo{registry,"ren_ShowUserThreadAnimInfo",// 0x10896c0
        "",SceneRenderSettings::showUserThreadAnimInfo};
    TConVar<bool> showSoundInfo{registry,"ren_ShowSoundInfo",               // 0x1089700
        "",SceneRenderSettings::showSoundInfo};
    TConVar<bool> showBoneBounds{registry,"ren_ShowBoneBounds",             // 0x1089740
        "",SceneRenderSettings::showBoneBounds};
    TConVar<bool> showEntityRoot{registry,"ren_ShowEntityRoot",             // 0x1089780
        "",SceneRenderSettings::showEntityRoot};
    TConVar<int> rows{registry,"screen_SnapRows",                           // 0x10897c0
        "Number of rows to have the camera view split the shots into",ScreenSnapSettings::rows};
    TConVar<int> columns{registry,"screen_SnapCols",                        // 0x1089800
        "Number of columns to have the camera view split the shots into",ScreenSnapSettings::columns};
    TConVar<bool> snap{registry,"screen_Snap",                              // 0x1089840
        "Take a multi-part screenshot",ScreenSnapSettings::snap};
    TConVar<bool> showFrameTime{registry,"ren_ShowFrameTime",               // 0x1089880
        "Display last frame and sim times as text.",SceneRenderSettings::showFrameTime};
    TConVar<bool> showFrameTimes{registry,"ren_ShowFrameTimes",             // 0x10898c0
        "Graphically show the frame times.",SceneRenderSettings::showFrameTimes};
    TConVar<float> frameTimeSeconds{registry,"ren_FrameTimeSeconds",        // 0x1089900
        "Number of seconds to display.",SceneRenderSettings::frameTimeSeconds};
    TConVar<bool> showNetworkStats{registry,"ren_ShowNetworkStats",         // 0x1089940
        "Show various network stats.",SceneRenderSettings::showNetworkStats};
    TConVar<bool> showBandwidthUsage{registry,"ren_ShowBandwidthUsage",     // 0x1089980
        "Show the amount of network bandwidth we are using.",SceneRenderSettings::showBandwidthUsage};
    CConFunc skeletons{registry,"ren_ShowSkeletons",                           // 0x10899c0
        "Show mesh skeletons",ToggleSkeletons};
    CConFunc fog{registry,"fogOfWarOverride",                                  // 0x1089a00
        "Override fog of war visualization settings",Fog};
    CConFunc depth{registry,"depthOfFieldOverride",                            // 0x1089a40
        "Override fog of war visualization settings",Depth};
    CConFunc shadow{registry,"shadowDepthOverride",                            // 0x1089a80
        "Override shadow depth settings",Shadow};
    TConVar<float> fogOffsetMultiplier{registry,"fog_OffsetMultiplier",      // 0x1089ac0
        "amount to fudge offset by to make fog go away as we zoom out",SceneRenderSettings::fogOffsetMultiplier};
    TConVar<float> sizeFudge{registry,"ren_SelectionSizeFudge",              // 0x1089b10
        "How much selection box extents are fudged (multiplier)",SceneRenderSettings::selection.params.sizeFudge};
    TConVar<float> heightFudge{registry,"ren_SelectionHeightFudge",          // 0x1089b50
        "How far off the ground selection boxes are fudged",SceneRenderSettings::selection.params.heightFudge};
    TConVar<float> unitScale{registry,"ren_UnitSelectionScale",              // 0x1089b90
        "How much unit selection box extents are scaled (multiplier)",SceneRenderSettings::selection.params.unitScale};
    TConVar<float> minPixels{registry,"ren_SelectBracketMinPixelSize",       // 0x1089bd0
        "Minimum selection bracket thickness in pixels.",SceneRenderSettings::selection.params.minPixels};
    TConVar<float> bracketSize{registry,"ren_SelectBracketSize",             // 0x1089c10
        "Default selection bracket thickness",SceneRenderSettings::selection.params.bracketSize};
    TConVar<unsigned> color{registry,"ren_SelectColor",                      // 0x1089c50
        "What color do we want the selection box?",SceneRenderSettings::selection.params.color};
    TConVar<bool> selectBrackets{registry,"ren_SelectBrackets",              // 0x1089c90
        "Toggle selection box rendering",SceneRenderSettings::selectBrackets};
    TConVar<bool> circular{registry,"ren_CircularSelectionBrackets",         // 0x1089cd0
        "Draw circular instead of square selection brackets",SceneRenderSettings::selection.params.circular};
    TConVar<float> rotateSpeed{registry,"ren_SelectBracketRotateSpeed",      // 0x1089d10
        "Default selection bracket rotation speed",SceneRenderSettings::selection.params.rotateSpeed};
    TConVar<std::string> technique{registry,"ren_SelectionTechnique",        // 0x1089d70
        "Default render technique for selection decal",SceneRenderSettings::selection.technique};
    TConVar<float> highlightScale{registry,"ren_HighlightScaleMultiplier",   // 0x1089ef0
        "Multiplies the highlight render selection with additional extent scale",SceneRenderSettings::selection.params.highlightScale};
    TConVar<bool> extraHighlight{registry,"ren_RenderExtraHighlightSelection",// 0x1089f30
        "Renders a sepearate indicator for the highlighted entity",SceneRenderSettings::selection.params.extraHighlight};
    TConVar<float> shadowFitPercent{registry,"ren_ShadowFitPercent",         // 0x1089ff0
        "",SceneRenderSettings::shadowFitPercent};
    TConVar<bool> shadowUseClippingBox{registry,"ren_ShadowUseClippingBox",  // 0x108a030
        "",SceneRenderSettings::shadowUseClippingBox};
};
} // namespace Moho::draw
