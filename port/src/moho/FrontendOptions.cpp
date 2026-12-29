#include "FrontendOptions.h"
#include "FrontendSkirmish.h"
#include "OptionsMenuLua.h"
#include "UISceneConsole.h"
#include "UIScenePath.h"
#include "UISceneRadio.h"
#include "UISceneScrollBar.h"
#include "UserOptions.h"
#include "UserOrderLua.h"

namespace Moho {
FrontendOptions::FrontendOptions(Console& registry):console(registry),commands(console,setup) {
    windows.primary.display=&display;
    host.configureScrollbar=[this](ui::Element& item) {
        if (item.kind!=ui::Kind::Scroll) return;
        auto& bar=item.style.widget.Scroll();
        bar.custom=true;
        bar.customLines=[this](int,float n) { menu.ScrollLines(n); };
        bar.customPages=[this](int,float n) { menu.ScrollPages(n); };
        bar.customPosition=[this](int,float n) { menu.ScrollTo(n); };
    };
    host.scrollRange=[](ui::Element& item,float min,float max,float start,float end) {
        if (item.kind==ui::Kind::Scroll) item.style.widget.Scroll().bounds={min,max,start,end};
    };
}

void FrontendOptions::Attach(ui::Scene* scene) {
    if (!scene) return;
    for (auto* item:scene->Layers()) if (item->kind==ui::Kind::List) {
        auto& list=menu.ListFor(*item);
        list.trackHover=item->style.list.hover;
        if (prepareList) prepareList(list);
        lists.emplace(item,&list);
    }
    for (auto* item:scene->Layers()) if (item->kind==ui::Kind::Scroll) {
        auto& bar=item->style.widget.Scroll();
        if (auto* list=bar.target?List(*bar.target):nullptr) bar.Bind(*list);
    }
}

ui::ListBox* FrontendOptions::List(const ui::Element& target) const {
    auto it=lists.find(&target);
    return it==lists.end()?nullptr:it->second;
}

void FrontendOptions::ReadDisplay() {
    if (!display.context) return;
    const auto& heads=display.context().heads;
    host.fullscreen=!heads.empty() && heads.front().fullscreen;
    host.viewCount=unsigned(heads.size());
}

void FrontendOptions::Initialize() {
    if (host.lua) {
        // A running match already owns the live session and console bindings.
        if (!host.inGame) {
            UserOrderLuaBindings::RegisterMenu(host.lua);
            console.Register(host.lua);
        }
        OptionsMenuBindings::Register(host.lua,menu);
        EnsureUserProfile(host.lua,"Default");
    }
    ReadDisplay();
    setup.settings.Register(display,!host.fullscreen,setup.allowAdapterOptions);
    menu.Initialize();
    Attach(menu.menu);
    Attach(menu.advanced);
}

void FrontendOptions::Shutdown() {
    lists.clear();
    menu.values.clear();
    if (menu.initialized) menu.Shutdown();
    menu.page=menu.advanced=nullptr;
    menu.dropdown=menu.list=menu.selected=menu.scrollbar=nullptr;
    menu.tabs={};
}

void FrontendOptions::Show(bool active) {
    if (active) ReadDisplay();
    menu.Activate(active);
}

bool FrontendOptions::Escape() {
    if (menu.BindingsVisible()) menu.HideBindings();
    else if (!menu.active) return false;
    else if (menu.dropdownOwner) menu.CloseDropDown();
    else {
        MauiEvent press;
        press.keyCode=1;
        auto action=menu.advanced && menu.advanced->visible?OptionsAction::AdvancedAccept:OptionsAction::Cancel;
        menu.Dispatch(action,press,nullptr);
    }
    return true;
}

// Both PC entry points use the same action names, auxiliary scene paths
// and radio controls. Each runtime owns its own stack and action table.
void FrontendOptions::BindScenes(ui::SceneRuntime& ui) {
    auto& actions=host;
    // A value change has its own cue in addition to any button sound
    // declared on the scene. Both the title and pause pages use it.
    actions.selectionSound=[&ui](const char* path) { ui.builtins.PlaySound(path); };
    actions.load=[&ui,&actions](const char* alias,const char* name) {
        // The auxiliary panels use the frontend_options directory and
        // append a suffix to its filename before the platform extension.
        const std::string key=name;
        constexpr char group[]="frontend_options";
        if (key.rfind("frontend_options_",0)!=0) return ui.stack.Load(alias,name);
        auto suffix=key.substr(sizeof(group)-1);
        auto path=ui::ScenePath(group,suffix.c_str(),actions.controller,
                                 ui.host.width,ui.host.height,[&ui](const char* p) {
            return ui.host.resolve && !ui.host.resolve(p).empty();
        });
        return ui.stack.Load(alias,path.c_str());
    };
    actions.remove=[&ui](const char* key) { ui.stack.Remove(key); };
    actions.unbind=[&ui](const char* key) { ui.actions.Unbind(key); };
    actions.bind=[&ui,this](const char* key,OptionsAction action) {
        ui.actions.Bind(key,[this,action](ui::Element& item,const MauiEvent& event,const std::string& arg) {
            return menu.Dispatch(action,event,&item,arg.c_str());
        });
    };
    actions.radio=[&ui](ui::Element& group,ui::Element& selected) {
        ui::SceneRadio radio;
        radio.BindTextures(ui.host.device,&ui.textures);
        radio.Changed(group,selected);
    };
    actions.toggle=[&ui](ui::Element& button,bool notify) {
        ui::SceneRadio radio;
        radio.BindTextures(ui.host.device,&ui.textures);
        radio.actions=ui.ticks.actions;
        radio.Select(button,true,notify);
    };
    actions.highlight=[](ui::Element& e,int value) {
        if (e.buttonState==value) return false;
        e.buttonState=value;
        return true;
    };
}

void FrontendSkirmish::BindOptions(FrontendOptions& panel) {
    options=&panel;
    auto& ui=host.runtime;
    auto& actions=panel.host;
    auto& menu=panel.menu;
    panel.display.user=host.state;
    panel.windows.primary.prefs=&host.preferences;
    actions.lua=host.state;
    actions.preferences=&host.preferences;
    actions.controller=host.controller;
    actions.navigation=&ui.ticks.navigation;
    actions.navigationChanged=&navigationChanged;
    actions.defaultFocus=&front.layer;
    actions.focus=mainHost.focus;
    actions.refresh=host.refresh;
    actions.mainMenu=setupHost.mainMenu;
    actions.localize=mainHost.localize;
    panel.BindScenes(ui);
    actions.wheel=mainHost.configureWheel;
    actions.dialog=[this](const DialogRequest& message) {
        if (host.showDialog) host.showDialog(message);
    };
    host.BindOptions(menu);
    host.options.initialize=[&panel,&ui] {
        panel.host.viewWidth=ui.host.width;
        panel.host.viewHeight=ui.host.height;
        panel.Initialize();
    };
    host.options.shutdown=[&panel] { panel.Shutdown(); };
    mainHost.options=[this,&panel](bool show) {
        panel.host.frontendActive=front.Active();
        panel.host.mainActive=main.active;
        panel.Show(show);
    };
}
} // namespace Moho
