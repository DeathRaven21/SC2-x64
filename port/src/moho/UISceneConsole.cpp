#include "UISceneConsole.h"
#include "UISceneDisplay.h"
#include "UISceneMovie.h"
#include "UISceneRadio.h"
#include "UISceneRadial.h"
#include "UISceneButton.h"
#include "UISceneScrollBar.h"
#include "UISceneSlider.h"
#include "UIStatusBar.h"
#include "UISceneCheckbox.h"
#include <algorithm>

namespace Moho::ui {
namespace {
thread_local SceneRuntime* active=nullptr;
void LoadScene(const ConsoleArgs& args) {                                     // 0xb28ad0
    if (active && args.size()>1) {
        auto* name=args[1].c_str();
        active->stack.Load(name,name);
    }
}
void CloseScene(const ConsoleArgs& args) {                                    // 0xb28b30
    if (active && args.size()>1) active->stack.Remove(args[1].c_str());
}
} // namespace

SceneCommands::SceneCommands(Console& registry)
    : load(registry,"UILoadScene","Loads a specified scene filename.",LoadScene),
      close(registry,"UICloseScene","Closes a specified scene filename.",CloseScene) {}

SceneRuntime::SceneRuntime(gpg::BdfIO& files,SceneDisplay& display)
    : previous(active),host(files),stack(host),builtins(stack) {
    host.display=&display;
    host.textures=&textures;
    host.ticks=&ticks;
    builtins.scroll=[](Element& item) -> SceneScroll* {
        return item.kind==Kind::Scroll?&item.style.widget.Scroll():nullptr;
    };
    ticks.actions=actions.Sink();
    ticks.handle=[this](Element& item,const MauiEvent& event) {
        auto dispatch=[this](Element& target,const MauiEvent& next) {
            return ticks.Dispatch(target,next);
        };
        if (item.kind==Kind::Radial) {
            auto& wheel=item.style.widget.Radial();
            const Scene* scene=nullptr;
            if (wheel.pointerId || wheel.sectorId) for (auto& entry:stack.Entries()) {
                const auto& layers=entry.scene->Layers();
                if (std::find(layers.begin(),layers.end(),&item)!=layers.end()) {
                    scene=entry.scene.get();
                    break;
                }
            }
            return wheel.Handle(item,scene,ticks,event);
        }
        if (item.kind==Kind::Edit) {
            const LayerList* layers=nullptr;
            if (event.type==MET_Char && event.keyCode==9) {
                for (auto& entry:stack.Entries()) {
                    auto& list=entry.scene->Layers();
                    if (std::find(list.begin(),list.end(),&item)!=list.end()) {
                        layers=&list;
                        break;
                    }
                }
            }
            return edits.Handle(item,event,layers,ticks.actions);
        }
        if (item.kind==Kind::Bar) return UIStatusBar::Handle(item,event,host.capture,ticks.actions);
        if (item.kind==Kind::Slider)
            return item.style.widget.Slider().Handle(item,event,host.capture,host.device);
        if (item.kind==Kind::Scroll)
            return item.style.widget.Scroll().Handle(item,event,host.capture,host.device,host.textures);
        if (item.kind==Kind::Button) {
            SceneButton button;
            button.device=host.device;
            button.textures=host.textures;
            button.actions=ticks.actions;
            button.dispatch=dispatch;
            return button.Handle(item,event);
        }
        if (item.kind==Kind::Checkbox) {
            SceneCheckbox checkbox;
            checkbox.device=host.device;
            checkbox.textures=host.textures;
            checkbox.actions=ticks.actions;
            checkbox.dispatch=dispatch;
            return checkbox.Handle(item,event);
        }
        if (item.kind!=Kind::Toggle && item.kind!=Kind::RadioGroup)
            return item.Dispatch(event,ticks.actions);
        SceneRadio radio;
        radio.BindTextures(host.device,host.textures);
        radio.actions=ticks.actions;
        radio.dispatch=dispatch;
        return radio.Handle(item,event);
    };
    active=this;
}

SceneRuntime::~SceneRuntime() {
    // A replacement UI can already be active when the old one is released.
    auto** link=&active;
    while (*link && *link!=this) link=&(*link)->previous;
    if (*link) *link=previous;
}

void SceneRuntime::Resize(int w,int h) {
    if (host.width==w && host.height==h) return;
    host.width=w;
    host.height=h;
    if (host.display) host.display->Resize(w,h);
}

SceneRuntime* SceneRuntime::Current() { return active; }

void SceneRuntime::Initialize(SceneScriptHost source) {
    if (!source.installActions) source.installActions=[this]{ builtins.Install(actions); };
    scripts.Initialize(source);
}

void SceneRuntime::SetInputDisabled(bool value) {
    disabled=value;
    if (inputChanged) inputChanged(value);
}

void SceneRuntime::ResumeMovies() const {
    // Slot +0x1c receives false even on inactive and invisible scenes.
    // The movie control resumes playback and the base control does nothing.
    if (movie) for (auto& entry:stack.Entries())
        for (auto* layer:entry.scene->Layers())
            if (auto* playback=movie(*layer)) playback->Suspend(false);
}
} // namespace Moho::ui