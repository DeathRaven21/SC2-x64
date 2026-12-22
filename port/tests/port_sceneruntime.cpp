#include "../src/moho/UISceneConsole.h"
#include "../src/moho/UISceneMovie.h"
#include "../src/moho/LanguageSettings.h"
using BaseIO=gpg::BdfIO;
using File=gpg::Bdf;
#include "scenestack_fixture.h"
#include "sceneruntime_fixture.h"

namespace sceneruntime {
using namespace Moho;
using namespace Moho::ui;
struct Native {
    Memory io;
    SceneDisplay display;
    SceneRuntime runtime{io,display};
    explicit Native(Case c) {
        io.data=c.Make();
        runtime.host.resolve=[](const char* key){ auto name=scenestack::Backing(key);Open(name.c_str());return name; };
        runtime.host.width=c.Width();runtime.host.height=c.Height();
        Check(SceneRuntime::Current()==&runtime && runtime.stack.Entries().empty());
        Check(display.visible && runtime.ticks.enabled && !runtime.ticks.navigation);
        Check(!runtime.ticks.focus && !runtime.ticks.deadline && runtime.ticks.rate==.3f);
        Check(!runtime.disabled && !runtime.inputChanged);
        auto& lang=LanguageSettings::Get();
        Check(lang.GetLanguageId()=="US" && lang.whitespaceWrap && !lang.audioTrack && !lang.subtitleChannel);
        runtime.Initialize({});
        Check(runtime.actions.Size()==9);
        runtime.textures.collecting=true;
        runtime.textures.collecting=false;
    }
    void Input(bool disabled,bool notify) {
        if (notify) runtime.inputChanged=Button;
        else runtime.inputChanged=nullptr;
        runtime.SetInputDisabled(disabled);
        Hooks(disabled,runtime.disabled);
    }
    void Enter(const char* command) {
        Console::Get().Execute(command);
        auto& entries=runtime.stack.Entries();
        Check(display.scenes.size()==entries.size());
        for (auto& entry:entries) Name(entry.alias.c_str());
    }
    void Resume() {
        std::vector<std::unique_ptr<SceneMovie>> movies;
        for (auto* scene:display.scenes) {
            scene->visible=false;
            scene->active=scene==display.scenes[0];
        }
        runtime.movie=[&](Element& item) {
            Layer(item.id);
            auto& m=movies.emplace_back(std::make_unique<SceneMovie>(item,nullptr));
            m->suspended=true;
            return m.get();
        };
        runtime.ResumeMovies();
        runtime.movie=nullptr;
        for (auto& m:movies) Check(!m->suspended);
    }
    void Choose() {
        auto* target=display.scenes.front()->Layers().front();
        runtime.host.current=runtime.host.capture=runtime.ticks.focus=target;
        runtime.textures.Queue("queued",*target);
    }
    void Verify(bool removed) {
        Check(bool(runtime.host.current)!=removed && bool(runtime.host.capture)!=removed);
        Check(bool(runtime.ticks.focus)!=removed && bool(runtime.textures.WidgetCount())!=removed);
        Hooks(bool(runtime.host.current),bool(runtime.host.capture));
    }
};
void Nested() {
    Memory io;
    io.data=Case{4}.Make();
    SceneDisplay display;
    auto first=std::make_unique<SceneRuntime>(io,display);
    {
        SceneRuntime second(io,display);
        Check(SceneRuntime::Current()==&second);
        Console::Get().Execute("UILoadScene nested");
        Check(!first->stack.Find("nested") && second.stack.Find("nested"));
    }
    Check(SceneRuntime::Current()==first.get() && display.scenes.empty());
    auto last=std::make_unique<SceneRuntime>(io,display);
    first.reset();
    Check(SceneRuntime::Current()==last.get());
    last.reset();
    Check(!SceneRuntime::Current());
    Console::Get().Execute("UILoadScene ignored");
    Console::Get().Execute("UICloseScene ignored");
    Console registry;
    {
        SceneCommands commands(registry);
        Check(registry.Find("UILoadScene") && registry.Find("UICloseScene"));
    }
    Check(!registry.Find("UILoadScene") && !registry.Find("UICloseScene"));
}
} // namespace sceneruntime
int main(int argc,char** argv) {
    sceneruntime::Nested();
    for (const char* name:{"UILoadScene","UICloseScene"}) {
        auto* cmd=Moho::Console::Get().Find(name);
        sceneruntime::Check(cmd);
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
    }
    int result=sceneruntime::Run<sceneruntime::Native>(argc,argv);
    sceneruntime::Check(!Moho::ui::SceneRuntime::Current());
    return result;
}