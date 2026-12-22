#include "../src/moho/UISceneConsole.h"
#include "../src/moho/UISceneMovie.h"
#include "../src/moho/UIDialog.h"
#include "../src/moho/D3DResources.h"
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
struct Sheet : ID3DTextureSheet {
    gpg::Vector3 GetSize() const override { return {16,16,1}; }
    std::shared_ptr<gpg::gal::Texture> GetTexture() const override { return {}; }
};
struct Device : ID3DDeviceResources {
    std::vector<std::string> names;
    std::shared_ptr<ID3DTextureSheet> LoadTexture(const char* path,ResourceWatcher* watcher,bool fallback) override {
        Check(!watcher && !fallback);
        names.emplace_back(path);
        return std::make_shared<Sheet>();
    }
};
void Dispatch() {
    Memory io;
    Device device;
    SceneDisplay display;
    SceneRuntime runtime(io,display);
    runtime.host.device=&device;
    runtime.host.width=1920;
    runtime.host.height=1080;
    Element group,first,second;
    group.kind=Kind::RadioGroup;
    first.kind=second.kind=Kind::Toggle;
    first.SetParent(&group);
    second.SetParent(&group);
    first.checked=true;
    second.selectionIndex=1;
    second.rect={10,20,100,200};
    second.AddActions(21,{{"checked","radio"}});
    second.AddActions(22,{{"clicked","radio"}});
    std::vector<int> events;
    auto onEvent=[&](Element& target,const MauiEvent& event,const std::string& arg) {
        Check(&target==&second && arg=="radio");
        events.push_back(event.type);
        return true;
    };
    runtime.actions.Bind("checked",onEvent);
    runtime.actions.Bind("clicked",onEvent);
    MauiEvent e;
    e.x=50;e.y=75;e.keyCode=1;
    e.type=MET_ButtonPress;
    Check(runtime.ticks.Dispatch(second,e) && second.buttonPressed && second.buttonState==2);
    e.type=MET_ButtonRelease;
    Check(runtime.ticks.Dispatch(second,e) && !second.buttonPressed && second.buttonState==1);
    Check(!first.checked && second.checked && group.radioSelection==1);
    Check(events==std::vector<int>({22,21}));
    Element control;
    control.name="waiting_1";
    control.style.image.tiled=true;
    Scene wait;
    wait.AddLayer(control);
    DialogHost host;
    host.controller=true;
    host.load=[&](const char* name,const char*) {
        return !std::strcmp(name,"wait_anim")?&wait:nullptr;
    };
    UIDialog dialog(host);
    dialog.Initialize();
    dialog.SetWaiting(true);
    Check(device.names.size()==1 && device.names[0].find("progress_u.dds")!=std::string::npos);
    Check(control.style.uv.x1==120 && control.style.uv.y1==67.5f);
    dialog.Update(0);
    Check(device.names.size()==2 && device.names[1].find("progress_o.dds")!=std::string::npos);
    dialog.Update(.5f);
    dialog.Update(.5f);
    Check(device.names.size()==3 && device.names[2]==device.names[0]);
    dialog.Shutdown();
}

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
    sceneruntime::Dispatch();
    for (const char* name:{"UILoadScene","UICloseScene"}) {
        auto* cmd=Moho::Console::Get().Find(name);
        sceneruntime::Check(cmd);
        std::printf("%s %s\n",cmd->Name(),cmd->Help());
    }
    int result=sceneruntime::Run<sceneruntime::Native>(argc,argv);
    sceneruntime::Check(!Moho::ui::SceneRuntime::Current());
    return result;
}