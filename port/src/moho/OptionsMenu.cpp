#include "OptionsMenu.h"
#include "MauiEvent.h"
#include "SimVectorCount.h"
#include <cstdlib>

namespace Moho {
namespace {
using Action=OptionsAction;
struct Binding { const char* name; Action action; };
constexpr Binding mouseActions[]{
    {"TabSelect",Action::Tab},{"OptAccept",Action::Accept},{"OptCancel",Action::Cancel},
    {"ResetOption",Action::Reset},{"OptionButton",Action::OptionButton},
    {"DecrementSlider",Action::Decrement},{"IncrementSlider",Action::Increment},
    {"StatusBarRelease",Action::Release},{"OptionDropDownSelect",Action::DropDown},
    {"ShowAdvancedVideoOptions",Action::Advanced},{"AdvancedVideoAccept",Action::AdvancedAccept},
    {"ShowKeyBindingsHandler",Action::ShowBindings},{"HideKeyBindingsHandler",Action::HideBindings}
};
constexpr Binding controllerActions[]{
    {"OptionsAnalogHandler",Action::Analog},{"OptionsButtonHandler",Action::Button},
    {"OptionSelectButtonHandler",Action::SelectButton},{"RadialSelectControls",Action::Controls},
    {"RadialSelectInterface",Action::Interface},{"RadialSelectAudioVideo",Action::AudioVideo},
    {"RadialSelectStorage",Action::Storage},{"OptionSelectUpdateToolTip",Action::Tooltip},
    {"ShowControlLayout",Action::Layout},{"ControlAnalogHandler",Action::LayoutAnalog},
    {"ControlButtonHandler",Action::LayoutButton}
};
constexpr auto options="frontend_options";
constexpr auto layoutName="frontend_options_conlayout";
constexpr auto pcAdvanced="pc_frontend_adv_video_options";
constexpr auto avName="frontend_options_audiovideo";
constexpr auto controlsName="frontend_options_controls";
constexpr auto uiName="frontend_options_interface";
} // namespace

void OptionsMenu::SceneVisible(ui::Scene* scene,bool show) {
    if (scene) host.transitions.SetVisible(*scene,show);
}
void OptionsMenu::Initialize() {
    if (initialized) return;
    if (host.controller) InitializeController();
    else InitializeMouse();
    initialized=true;
}

void OptionsMenu::InitializeMouse() {
    menu=host.load(options,options);
    SceneVisible(menu,false);
    advanced=host.load(pcAdvanced,"frontend_options_videoadv");
    SceneVisible(advanced,false);
    layout=host.load(layoutName,layoutName);
    SceneVisible(layout,false);
    if (menu) {
        list=menu->Find("dropdown_listbox");
        dropdown=menu->Find("g_dropdown");
        tabs={menu->Find("g_controls"),menu->Find("g_interface"),menu->Find("g_sound"),menu->Find("g_video")};
    }
    for (const auto& cb:mouseActions) host.bind(cb.name,cb.action);
    if (menu) if (auto* button=menu->Find("btn_controls")) SelectTab(*button);
    if (!layout) return;
    for (int row=1;row<=12;++row) {
        auto key="key_"+std::to_string(row);
        if (keys.size()==keys.capacity()) keys.reserve(SimVectorAppendCapacity<12>(keys.size()));
        keys.push_back({layout->Find(key.c_str()),layout->Find((key+"_bind").c_str()),
                        layout->Find((key+"_action").c_str())});
    }
    scrollbar=layout->Find("scrollbar");
    if (scrollbar && host.configureScrollbar) host.configureScrollbar(*scrollbar);
}
void OptionsMenu::InitializeController() {
    menu=host.load(options,"frontend_select_options");
    audioVideo=host.load(avName,avName);
    controls=host.load(controlsName,controlsName);
    interfacePage=host.load(uiName,uiName);
    layout=host.load(layoutName,layoutName);
    for (auto* scene:{menu,audioVideo,controls,interfacePage,layout}) SceneVisible(scene,false);
    for (const auto& cb:controllerActions) host.bind(cb.name,cb.action);
    SetLayout(layoutIndex);
    if (menu && host.wheel) if (auto* wheel=menu->Find("rs_menu_wheel")) host.wheel(*wheel,12);
}
void OptionsMenu::Shutdown() {
    if (host.controller) {
        // The controller teardown drops both handlers twice.
        for (int i:{0,1,2,3,4,5,6,7,9,10,8,9,10}) host.unbind(controllerActions[i].name);
        for (auto* alias:{avName,controlsName,uiName}) host.remove(alias);
    } else {
        for (const auto& cb:mouseActions) host.unbind(cb.name);
        host.remove(pcAdvanced);
    }
    menu=audioVideo=controls=interfacePage=layout=nullptr;
    dropdownOwner=nullptr;
    lists.clear();
    keyOffset=0;
    keys.clear();
    host.remove(layoutName);
    host.remove(options);
    active=initialized=false;
}

void OptionsMenu::Activate(bool show) {
    if (!initialized) Initialize();
    if (active==show) return;
    active=show;
    SetVisible(show);
}
void OptionsMenu::SetVisible(bool show) {
    if (show) {
        CloseDropDown();
        SceneVisible(menu,true);
        if (!host.controller) page=menu;
        else if (menu && host.focus) if (auto* wheel=menu->Find("rs_menu_wheel")) host.focus(wheel);
        LoadValues();
        DisplayValues();
        if (host.controller && menu) {
            if (auto* group=menu->Find("g_frontend")) group->SetVisible(!host.inGame);
            if (auto* group=menu->Find("g_ingame")) group->SetVisible(host.inGame);
        }
        if (host.inGame && !host.pauseBlocked && !(host.blocksCancel && host.blocksCancel()) && host.pause)
            host.pause(true);
    } else {
        SceneVisible(menu,false);
        if (host.controller) {
            auto& target=host.inGame?host.gameMenu:host.mainMenu;
            if (target) target(true);
        }
        if (host.inGame && !host.pauseBlocked && host.pause) host.pause(false);
    }
    if (!host.controller) return;
    if (show && host.inGame && !host.gesturesHidden) {
        if (host.hideGestures) host.hideGestures();
        if (host.clearPointer) host.clearPointer();
    }
    if (page) {
        SceneVisible(page,false);
        page=nullptr;
        if (host.navigation) *host.navigation=false;
    }
}

void OptionsMenu::Close(bool save) {
    if (save) SaveValues(false,false);
    Activate(false);
}

void OptionsMenu::SelectTab(ui::Element& button) {
    CloseDropDown();
    for (int i=0;i<4;++i) if (tabs[i]) tabs[i]->SetVisible(button.selectionIndex==i);
    if (host.radio && menu) if (auto* radio=menu->Find("rg_topbuttons")) host.radio(*radio,button);
}
void OptionsMenu::CloseDropDown() {
    if (!list) return;
    list->SetVisible(false);
    if (menu && list==menu->Find("dropdown_scrollbox")) list=menu->Find("dropdown_listbox");
    if (dropdown) {
        dropdownOwner=nullptr;
        if (host.closeDropDown) host.closeDropDown(*dropdown);
    }
}
void OptionsMenu::ShowAdvanced(bool show) {
    CloseDropDown();
    auto* scene=show?advanced:menu;
    SceneVisible(show?menu:advanced,false);
    SceneVisible(scene,true);
    dropdown=scene?scene->Find("g_dropdown"):nullptr;
    list=scene?scene->Find("dropdown_listbox"):nullptr;
}
void OptionsMenu::SelectPage(ui::Scene* next) {
    SceneVisible(menu,false);
    page=next;
    if (!page) return;
    SceneVisible(page,true);
    if (host.focus) host.focus(page->Find("g_selection_group"));
    selected=page->Find("selection01");
    if (host.navigation) *host.navigation=true;
    if (host.navigationChanged) *host.navigationChanged=true;
    DisplayValues();
}
void OptionsMenu::ShowLayout() {
    SceneVisible(layout,true);
    if (layout && host.focus) host.focus(layout->Find("rg_nav"));
    SceneVisible(page,false);
}
void OptionsMenu::HideLayout() {
    SceneVisible(layout,false);
    if (page && host.focus) host.focus(page->Find("g_selection_group"));
    SceneVisible(page,true);
}
void OptionsMenu::SetLayout(int index) {
    layoutIndex=index;
    if (!layout) return;
    constexpr const char* groups[]{"g_selection","g_commands","g_camera"};
    constexpr const char* buttons[]{"btn_selection","btn_commands","btn_camera"};
    for (auto* key:groups) if (auto* g=layout->Find(key)) g->SetVisible(false);
    if (unsigned(index)>=3) return;
    if (auto* b=layout->Find(buttons[index])) {
        b->checked=true;
        if (host.toggle) host.toggle(*b,initialized);
    }
    if (auto* g=layout->Find(groups[index])) g->SetVisible(true);
}
void OptionsMenu::NextLayout() {
    if (unsigned(layoutIndex)<3) SetLayout((layoutIndex+1)%3);
}
void OptionsMenu::PreviousLayout() {
    if (unsigned(layoutIndex)<3) SetLayout((layoutIndex+2)%3);
}
void OptionsMenu::ShowBindings() {
    if (!layout || host.bindingsBlocked || (host.frontendActive && !host.mainActive)) return;
    SceneVisible(layout,true);
    PopulateBindings();
}
void OptionsMenu::HideBindings() { SceneVisible(layout,false); }

void OptionsMenu::BackSound() {
    if (host.backSound) host.backSound("SC2/UI/Controller/snd_UI_controler_unit_Back");
}
bool OptionsMenu::Dispatch(OptionsAction action,const MauiEvent& event,ui::Element* source,const char* argument) {
    switch (action) {
    case Action::Tab:                                                         // 0xc64b10
        if (event.keyCode==1 && source) { CloseDropDown();SelectTab(*source); }
        break;
    case Action::Accept:                                                      // 0xc64ba0
        if (event.keyCode==1) {
            CloseDropDown();
            Close(true);
        }
        break;
    case Action::Cancel:                                                      // 0xc64c30
        if (event.keyCode==1) { CloseDropDown();Close(false); }
        break;
    case Action::Reset:                                                       // 0xc64cb0
        if (event.keyCode==1) { CloseDropDown();ResetGroup(argument); }
        break;
    case Action::DropDown:                                                    // 0xc64d40
        if (event.keyCode==1 && source) {
            int index=ListFor(*source).Selected();
            if (index>=0) Choose(source->userData,index);
        }
        break;
    case Action::Decrement:                                                  // 0xc64de0
    case Action::Increment:                                                  // 0xc64e60
    case Action::Release:                                                    // 0xc64ee0
        if (event.keyCode==1) {
            CloseDropDown();
            StepSlider(argument,action!=Action::Decrement);
        }
        break;
    case Action::OptionButton:                                                // 0xc64f60
        if (event.keyCode==1) {
            auto* label=menu?menu->Find(argument):nullptr;
            if (!label && advanced) label=advanced->Find(argument);
            if (label) {
                auto* previous=dropdownOwner;
                CloseDropDown();
                if (previous!=label) OpenDropDown(*label);
            }
        }
        break;
    case Action::Advanced:                                                    // 0xc65970, 0xc65aa0
    case Action::AdvancedAccept:
        if (event.keyCode==1) ShowAdvanced(action==Action::Advanced);
        break;
    case Action::ShowBindings:                                                // 0xc65dd0
        if (event.keyCode==1) { CloseDropDown();ShowBindings(); }
        break;
    case Action::HideBindings:                                                // 0xc65e50
        if (event.keyCode==1) HideBindings();
        break;
    case Action::SelectButton:                                                // 0xc65620
        if (event.type==MET_JoystickButtonRelease && event.button==EMJB_B) {
            Activate(false);
            BackSound();
        }
        break;
    case Action::Analog: Analog(event);break;                                 // 0xc65510
    case Action::Button: return Button(event,argument);                         // 0xc65040
    case Action::Controls: SelectPage(controls);break;                         // 0xc656f0
    case Action::Interface: SelectPage(interfacePage);break;                   // 0xc65760
    case Action::AudioVideo: SelectPage(audioVideo);break;                     // 0xc657d0
    case Action::Storage: break;                                               // 0xc65840
    case Action::Tooltip:                                                      // 0xc658a0
        if (menu) if (auto* label=menu->Find("label_tooltip"))
            label->style.text=host.localize?host.localize("option_select_tooltips",argument):argument;
        break;
    case Action::Layout: ShowLayout();break;                                  // 0xc65bd0
    case Action::LayoutAnalog:                                                 // 0xc65c40
        if (event.type==MET_JoystickAnalogMotion && event.axis==EMJA_LeftThumbstick &&
            std::abs(int(event.joystickX))>7849) {
            if (event.sampleX>7849) NextLayout();
            else if (event.sampleX< -7849) PreviousLayout();
        }
        break;
    case Action::LayoutButton:                                                 // 0xc65cf0
        if (event.type==MET_JoystickButtonRelease && (event.button==EMJB_A || event.button==EMJB_B)) {
            HideLayout();
            BackSound();
        }
        break;
    default:return false;
    }
    return true;
}
} // namespace Moho
