#include "UIDialog.h"
#include "UISceneConsole.h"
#include <string>

namespace Moho {
namespace {
constexpr const char* events[]={
    "DialogButton1Press","DialogButton2Press","DialogButton3Press","DialogButtonHandler"
};
constexpr const char* selected="/textures/ui/common/360/hd/loadscreen/progress_o.dds";
constexpr const char* ordinary="/textures/ui/common/360/hd/loadscreen/progress_u.dds";
constexpr const char* accept="SC2/SC2/Interface/XBOX360/FrontEnd/snd_UI_360_Frontend_Generic_Select";
constexpr const char* cancel="SC2/UI/Controller/snd_UI_controler_Click_cancel";
} // namespace

void UIDialog::Initialize() {
    responses={};
    open=false;
    initialized=true;
    auto load=[&](ui::Scene*& scene,const char* alias,const char* name) {
        scene=host.load?host.load(alias,name):nullptr;
        if (scene) host.transitions.SetVisible(*scene,false);
    };
    load(normal,"dialog","ingame_dialog");
    load(tutorial,"tutorial_dialog","ingame_tutorial_tip");
    if (host.controller) {
        if (host.bind) host.bind(events[3],DialogAction::Controller);
        load(wait,"wait_anim","/ui/scenes/wait_anim/wait_anim.bdf");
    } else if (host.bind) {
        for (unsigned i=0;i<3;++i) host.bind(events[i],DialogAction(i));
    }
}

void UIDialog::Shutdown() {
    if (host.controller) {
        if (host.unbind) host.unbind(events[3]);
        if (host.remove) host.remove("wait_anim");
    } else if (host.unbind) {
        for (unsigned i=0;i<3;++i) host.unbind(events[i]);
    }
    // The original drops both references but removes only the dialog alias.
    if (host.remove) host.remove("dialog");
    normal=tutorial=wait=nullptr;
    initialized=false;
}

void UIDialog::Progress(unsigned active) {
    for (unsigned i=0;i<8;++i) {
        std::string name="waiting_"+std::to_string(i+1);
        if (auto* item=wait->Find(name.c_str())) {
            auto* path=i==active?selected:ordinary;
            auto* runtime=ui::SceneRuntime::Current();
            if (runtime) {
                auto& scene=runtime->host;
                item->style.image.SetTexture(*item,scene.device,path,scene.textures,
                                             unsigned(scene.width),unsigned(scene.height));
            } else item->style.image.SetTexture(*item,nullptr,path);
        }
    }
}

void UIDialog::SetWaiting(bool visible) {
    if (!wait) return;
    host.transitions.SetVisible(*wait,visible);
    remaining=0;
    if (host.raise) host.raise(wait);
    Progress(8);
    step=0;
}

void UIDialog::Update(float elapsed) {
    if (!wait || !wait->visible) return;
    remaining-=elapsed;
    if (remaining<=0) {
        Progress(step);
        if (++step>=8) step=0;
        remaining=0.5f;
    }
}

void UIDialog::SetVisible(bool show) {
    if (!initialized) return;
    if (auto* scene=Current()) host.transitions.SetVisible(*scene,show);
    const bool changed=show!=open;
    if (show) {
        if (host.raise) host.raise(Current());
        previous=host.focused?host.focused():nullptr;
        if (host.controller && Current() && host.focus)
            if (auto* item=Current()->Find("g_main")) host.focus(item);
    } else if (open && host.controller) {
        if (host.focus) host.focus(previous);
        previous=nullptr;
        SetWaiting(false);
        if (host.worldView && host.focused && host.focused()==host.worldView && host.restoreWorld)
            host.restoreWorld();
    }
    if (pause && changed && host.requestPause) host.requestPause(show);
    open=show;
}

void UIDialog::Show(const DialogRequest& request) {
    useTutorial=request.tutorial;
    if (!Current() || host.blocked) return;
    SetVisible(false);
    if (host.controller && host.controllerBlocked) return;
    unsigned count=0;
    for (unsigned i=0;i<3;++i)
        if (request.labels[i] && *request.labels[i]) count=i+1;
    pause=request.pause;
    auto* scene=Current();
    if (!scene) return;
    if (auto* text=scene->Find("t_dialog")) text->style.text=request.text?request.text:"";
    if (host.controller) {
        const char* names[]={"a","b"};
        const char* labels[]={"label_a_context","label_b_context"};
        for (unsigned i=0;i<2;++i) {
            if (auto* b=scene->Find(names[i])) b->SetVisible(i<count);
            if (i<count && request.labels[i])
                if (auto* label=scene->Find(labels[i])) label->style.text=request.labels[i];
        }
    } else {
        if (auto* group=scene->Find("g_buttons")) group->SetVisible(false);
        const auto suffix="_"+std::to_string(count);
        if (auto* group=scene->Find(("g_button"+suffix).c_str())) group->SetVisible(true);
        for (unsigned i=0;i<3;++i) {
            auto name=std::to_string(i+1)+suffix;
            auto* button=scene->Find(("b_"+name).c_str());
            auto* label=scene->Find(("t_"+name).c_str());
            if (!button || !label) continue;
            button->SetVisible(request.labels[i]!=nullptr);
            if (request.labels[i]) label->style.text=request.labels[i];
        }
    }
    responses=request.callbacks;
    SetVisible(true);
    if (request.waiting) SetWaiting(true);
}

void UIDialog::Press(unsigned index) {
    if (index>=responses.size()) return;
    SetVisible(false);
    if (auto action=responses[index]) action();
}

bool UIDialog::Dispatch(DialogAction action,const MauiEvent& event) {
    if (action!=DialogAction::Controller) {
        if (event.type!=MET_ButtonRelease || event.keyCode==1) Press(unsigned(action));
    } else if (event.type==MET_JoystickButtonRelease &&
               (event.button==EMJB_A || event.button==EMJB_B) && Current()) {
        bool first=event.button==EMJB_A;
        auto* control=Current()->Find(first?"a":"b");
        if (control && control->visible) {
            Press(first?0:1);
            if (host.play) host.play(first?accept:cancel);
        }
    }
    return false;
}
} // namespace Moho