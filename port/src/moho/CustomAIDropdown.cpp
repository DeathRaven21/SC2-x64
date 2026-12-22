#include "CustomAIMenu.h"

namespace Moho::UICustomAI {
namespace {
AIOption<OptionSelection>* Lookup(const Menu& menu,ui::Element* p) {
    auto* entry=menu.index.Find(p);
    return entry && entry->type==ECAIT_Selection?static_cast<AIOption<OptionSelection>*>(entry):nullptr;
}

void ClearHighlight(Menu& menu) {
    if (!menu.selection) return;
    auto* option=Lookup(menu,menu.selection);
    if (!option || !option->controls || !option->controls->highlighted) return;
    option->controls->highlighted=false;
    if (menu.host.clearHighlight) menu.host.clearHighlight(*menu.selection);
}
void Hide(ui::Element* p) {
    if (p) p->SetVisible(false);
}
} // namespace

void Menu::ShowDropdown(ui::Element* trigger,bool close) {
    if (close) {
        Hide(dropdown);
        Hide(background);
        ClearHighlight(*this);
        selection=nullptr;
        return;
    }
    auto* option=Lookup(*this,trigger);
    if (!option || !option->controls || !background || !dropdown) return;
    auto& controls=*option->controls;
    if (dropdown->visible && selection==controls.button) {
        // Toggling the current button skips the explicit highlight event.
        Hide(dropdown);
        Hide(background);
        selection=nullptr;
        return;
    }
    if (selection!=controls.button) ClearHighlight(*this);
    selection=controls.button;
    const auto names=option->value.names;
    list.Clear();
    for (const auto& name:names) list.Append(name.c_str());
    list.Fit(true);
    if (controls.track) {
        const auto r=controls.track->rect;
        const unsigned h=unsigned(dropdown->rect.y1)-unsigned(dropdown->rect.y0);
        background->rect={r.x0,r.y0,r.x1,int(unsigned(r.y0)+h+20)};
        background->rotation=controls.track->rotation;
        background->order=1029;
        dropdown->rect={int(unsigned(r.x0)+15),int(unsigned(r.y0)+5),
                        int(unsigned(r.x1)-5),int(unsigned(r.y0)+h+5)};
        dropdown->rotation=0;
        dropdown->order=1030;
    }
    if (scene) {
        scene->RaiseLayer(background);
        scene->RaiseLayer(dropdown);
    }
    background->SetVisible(true);
    dropdown->SetVisible(true);
    Hide(up);Hide(down);Hide(scrollbar);Hide(downEnd);
}

void Menu::PickSelection(ui::ListBox& source) {
    auto* entry=Lookup(*this,selection);
    if (!entry) return;
    const int i=source.Selected();
    if (unsigned(i)>=entry->value.names.size()) return;
    auto name=entry->value.names[i];
    entry->value.Select(name);
    if (entry->controls && entry->controls->value) entry->controls->value->style.text=name;
    ShowDropdown(nullptr,true);
    if (!entry->reloadRequest.empty()) ApplyPreset(ECustomAIDiff(source.Selected()+1));
    else if (entry->preset) RefreshPreset();
}
} // namespace Moho::UICustomAI