#include "SkirmishMenu.h"
#include "UISceneNavigation.h"
#include <cstdlib>

namespace Moho {
SkirmishMenu::Option* SkirmishMenu::FindOption(const std::string& key) {
    for (auto& option:options) if (option.key==key) return &option;
    return nullptr;
}

std::string SkirmishMenu::OptionKey(int index) const {
    for (const auto& option:options) if (option.index==index) return option.key;
    return {};
}

void SkirmishMenu::FillOptionList(int index) {
    if (!menu || !index) return;
    for (const auto& option:options) {
        if (option.index!=index) continue;
        if (auto* item=menu->Find("lb_option")) {
            optionList.element=item;
            optionList.Clear();
            for (const auto& choice:option.values) optionList.Append(choice.name.c_str());
        }
    }
}

void SkirmishMenu::RefreshOptions() {
    if (!Current()) return;
    GSMGameData game;
    host.session->ReadGame(game);
    ApplyOptions(game,false);
    DisplayOptions(game);
}

void SkirmishMenu::SetOption(int selected) {
    auto* item=menu?menu->Find("lb_option"):nullptr;
    if (item && item->userData) {
        for (auto& option:options)
            if (option.index==item->userData) option.selected=selected;
    }
    RefreshOptions();
}

void SkirmishMenu::CycleOption(const std::string& key,bool next) {
    auto* option=FindOption(key);
    if (!option) return;
    auto& selected=option->selected;
    const int count=int(option->values.size());
    if (next) {
        selected=int(unsigned(selected)+1);
        if (selected>=count) selected=0;
    } else {
        selected=int(unsigned(selected)-1);
        if (selected<0) selected=count-1;
    }
    RefreshOptions();
}

void SkirmishMenu::ShowGameOption(ui::Element& source,const std::string& argument) {
    auto* list=menu?menu->Find("lb_option"):nullptr;
    if (!list || !Current()) return;
    if (list->visible) {
        CloseDropdowns();
        return;
    }
    if (!host.session->Active()) return;
    CloseDropdowns();
    list->SetVisible(true);
    list->userData=std::atoi(argument.c_str());
    optionList.element=list;
    FillOptionList(list->userData);
    optionList.Fit(false);
    PlaceDropdown(*list,source,list->userData);
}

void SkirmishMenu::GameOptionSelect(ui::Element& source) {
    CloseDropdowns();
    if (ui::ControlType(source.kind)!=10) return;
    auto& list=&source==mapList.element?mapList:&source==playerList.element?playerList:optionList;
    if (list.selected!=-1) SetOption(list.selected);
}
} // namespace Moho
