#include "UISceneBuiltins.h"
#include "UISceneStack.h"
#include "UISceneMenu.h"
#include "MauiEvent.h"
#include "SoundManager.h"
#include "Console.h"
#include "../gpg/FloatMath.h"

namespace Moho::ui {
SceneScroll::Range SceneScroll::GetRange() const {
    return custom?bounds:query?query(axis):Range{};
}

void SceneScroll::Move(Step step) const {
    auto& move=custom?customLines:lines;
    if (!move) return;
    int direction=axis;
    float amount;
    switch (step) {
    case Up: amount=-1;break;
    case Down: amount=1;break;
    case Top: amount=-GetRange()[1];break;
    case Bottom: amount=gpg::LoadX87(GetRange()[1]);break;
    default: return;
    }
    move(direction,amount);
}

const SceneEntry* SceneBuiltins::Owner(const Element& item) const {
    for (auto& entry:stack.Entries()) {
        const auto& layers=entry.scene->Layers();
        if (std::find(layers.begin(),layers.end(),&item)!=layers.end()) return &entry;
    }
    return nullptr;
}

void SceneBuiltins::Scroll(Element& child,const MauiEvent& event,SceneScroll::Step step) {
    auto* parent=static_cast<Element*>(child.parent);
    if (!parent || parent->kind!=Kind::Scroll || event.keyCode!=1 || !scroll) return;
    if (auto* bar=scroll(*parent)) bar->Move(step);
}

bool SceneBuiltins::PlaySound(const char* name) const {
    if (play) return play(name);
    SoundHandle sound;
    if (!SoundManager::Get().GetEvent(name,sound)) return false;
    sound.Start();
    return true;
}

void SceneBuiltins::Install(SceneActions& table) {
    table.Bind("PlaySound",[this](Element&,const MauiEvent&,const std::string& name) {
        return PlaySound(name.c_str());
    });
    table.Bind("PlayAnimation",[this](Element& item,const MauiEvent&,const std::string& name) {
        if (auto* entry=Owner(item))
            if (auto* anim=entry->animations.Find(name.c_str())) anim->Play(false);
        return true;
    });
    table.Bind("StopAnimation",[this](Element& item,const MauiEvent&,const std::string& name) {
        if (auto* entry=Owner(item))
            if (auto* anim=entry->animations.Find(name.c_str())) anim->Stop();
        return true;
    });
    table.Bind("ConsoleExecute",[this](Element&,const MauiEvent&,const std::string& text) {
        if (execute) execute(text.c_str());
        else Console::Get().Execute(text.c_str());
        return true;
    });
    auto button=[this](SceneScroll::Step step) {
        return [this,step](Element& item,const MauiEvent& event,const std::string&) {
            Scroll(item,event,step);
            return true;
        };
    };
    table.Bind("ScrollUpButton",button(SceneScroll::Up));
    table.Bind("ScrollDownButton",button(SceneScroll::Down));
    table.Bind("ExpandMenuItem",[this](Element& item,const MauiEvent&,const std::string&) {
        auto* root=static_cast<Element*>(item.parent);
        if (root && root->kind==Kind::Menu)
            if (auto* owner=Owner(*root))
                if (auto layout=SceneMenu::Find(*owner->file,*root)) layout->Expand(*root,&item);
        return true;
    });
    table.Bind("ScrollToTop",button(SceneScroll::Top));
    table.Bind("ScrollToBottom",button(SceneScroll::Bottom));
}
} // namespace Moho::ui