#include "sceneoverride_fixture.h"
#include "../src/moho/SceneRender.h"
#include "../src/moho/Console.h"
#include "../src/moho/ThreadDispatch.h"

namespace sceneoverride {
using Settings=Moho::draw::SceneRenderSettings;
struct Native {
    Moho::Console& commands=Moho::Console::Get();
    Native() {
        for (auto* name:names) {
            auto* cmd=commands.Find(name);
            Check(cmd);
            std::printf("%s %s\n",cmd->Name(),cmd->Help());
        }
        { Moho::CConFunc temp(commands,"temp","",[](const auto&){});Check(commands.Find("temp")); }
        Check(!commands.Find("temp"));
    }
    ~Native() { Bind(false); }
    void Bind(bool present) { Settings::setSkeletons=present?Skeleton:nullptr; }
    void Execute(const char* text) { commands.Execute(text); }
    void Report() {
        for (bool b:{Settings::showSkeletons,Settings::fogOverride,Settings::fogEnabled,
                     Settings::depthOfFieldOverride}) floats::Print(U(b));
        floats::Print(Settings::depthValues);
        floats::Print(U(Settings::shadowDepthOverride));
        floats::Print(Settings::shadowDepth);
        std::puts("");
    }
};
} // namespace sceneoverride
int main(int argc,char** argv) {
    Moho::MainThreadDispatcher().RegisterCurrentThread();
    return sceneoverride::Run<sceneoverride::Native>(argc,argv);
}