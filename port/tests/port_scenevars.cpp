#include "scenevars_fixture.h"
#include "../src/moho/SceneRender.h"
#include "../src/moho/Console.h"
#include "../src/moho/ThreadDispatch.h"

namespace scenevars {
using namespace Moho::draw;
struct Native {
    Moho::Console& commands=Moho::Console::Get();
    void Configure(Value count,const char** args) {
        SceneRenderSettings::Configure(Moho::CommandLine(count,args));
    }
    void Describe(const char* key) {
        auto* cmd=commands.Find(key);
        if (!cmd) std::abort();
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
    }
    void Execute(const char* text) { commands.Execute(text); }
    static void Field(bool value) { std::printf(" %x",unsigned(value)); }
    template<class T> static void Field(T value) {
        Value bits;
        static_assert(sizeof value==sizeof bits);
        std::memcpy(&bits,&value,sizeof bits);
        std::printf(" %x",bits);
    }
    void Report() {
        Field(SceneRenderSettings::renderSelectedRanges);
        Field(SceneRenderSettings::renderHighlightedRanges);
        Field(SceneRenderSettings::renderBuildRanges);
        Field(SceneRenderSettings::rangeFill);
        Field(SceneRenderSettings::innerThicknessCoeff);
        Field(SceneRenderSettings::outerThicknessCoeff);
        Field(SceneRenderSettings::bandwidthDisplaySeconds);
        Field(SceneRenderSettings::bandwidthDisplayKernel);
        Field(SceneRenderSettings::colorCorrect);
        Field(SceneRenderSettings::bloomStar);
        Field(SceneRenderSettings::renderNothing);
        Field(SceneRenderSettings::oblivion);
        Field(SceneRenderSettings::ui);
        Field(SceneRenderSettings::fx);
        Field(SceneRenderSettings::showWireframe);
        Field(SceneRenderSettings::playableBoundary);
        Field(SceneRenderSettings::ranges);
        Field(SceneRenderSettings::distanceFog);
        Field(SceneRenderSettings::bloom);
        Field(SceneRenderSettings::depthOfField);
        Field(SceneRenderSettings::onlyFirstView);
        Field(SceneRenderSettings::terrainMips);
        Field(SceneRenderSettings::terrainNormals);
        Field(SceneRenderSettings::terrainDynamicLights);
        Field(SceneRenderSettings::terrainDynamicDecals);
        Field(SceneRenderSettings::terrain);
        Field(SceneRenderSettings::unitMips);
        Field(SceneRenderSettings::unitNormals);
        Field(SceneRenderSettings::unitLODs);
        Field(SceneRenderSettings::debugShadowColor);
        Field(SceneRenderSettings::shadowColor);
        Field(SceneRenderSettings::resolveSceneDepth);
        Field(SceneRenderSettings::water);
        Field(SceneRenderSettings::clearColor);
        Field(SceneRenderSettings::skyDome);
        Field(SceneRenderSettings::fogOfWar);
        Field(SceneRenderSettings::fogOfWarFeather);
        Field(SceneRenderSettings::fogOfWarShrink);
        Field(SceneRenderSettings::intelFeather);
        Field(SceneRenderSettings::intelNearZoomAmount);
        Field(SceneRenderSettings::intelFarZoomAmount);
        Field(SceneRenderSettings::showBoneNames);
        Field(SceneRenderSettings::hideSecondary);
        Field(SceneRenderSettings::mouseAutoFocus);
        Field(SceneRenderSettings::showControlUnderMouse);
        Field(SceneRenderSettings::enableHook);
        Field(SceneRenderSettings::showAnimInfo);
        Field(SceneRenderSettings::showUserThreadAnimInfo);
        Field(SceneRenderSettings::showSoundInfo);
        Field(SceneRenderSettings::showBoneBounds);
        Field(SceneRenderSettings::showEntityRoot);
        Field(ScreenSnapSettings::rows);
        Field(ScreenSnapSettings::columns);
        Field(ScreenSnapSettings::snap);
        Field(SceneRenderSettings::showFrameTime);
        Field(SceneRenderSettings::showFrameTimes);
        Field(SceneRenderSettings::frameTimeSeconds);
        Field(SceneRenderSettings::showNetworkStats);
        Field(SceneRenderSettings::showBandwidthUsage);
        Field(SceneRenderSettings::fogOffsetMultiplier);
        Field(SceneRenderSettings::selection.params.sizeFudge);
        Field(SceneRenderSettings::selection.params.heightFudge);
        Field(SceneRenderSettings::selection.params.unitScale);
        Field(SceneRenderSettings::selection.params.minPixels);
        Field(SceneRenderSettings::selection.params.bracketSize);
        Field(SceneRenderSettings::selection.params.color);
        Field(SceneRenderSettings::selectBrackets);
        Field(SceneRenderSettings::selection.params.circular);
        Field(SceneRenderSettings::selection.params.rotateSpeed);
        std::printf(" %s",SceneRenderSettings::selection.technique.c_str());
        Field(SceneRenderSettings::selection.params.highlightScale);
        Field(SceneRenderSettings::selection.params.extraHighlight);
        Field(SceneRenderSettings::shadowFitPercent);
        Field(SceneRenderSettings::shadowUseClippingBox);
        std::puts("");
    }
};
} // namespace scenevars
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return scenevars::Run<scenevars::Native>(argc,argv);
}
