#include "LocalOptionsView.h"
#include "UISceneListInput.h"
#include "AniLuaInternal.h"
#include "DiskBdf.h"
#include "FrontendOptions.h"
#include "GamePauseMenu.h"
#include "SoundManager.h"
#include "UISceneButton.h"
#include "UISceneConsole.h"
#include "UIScenePath.h"
#include "UISceneScrollBar.h"
#include "UserOptions.h"
#include "VirtualFileSystem.h"
#include <stdexcept>
#include <utility>
extern "C" {
#include <lua.h>
}

namespace Moho::ui {
namespace {
LuaObject Global(lua_State* L,const char* name) {
    lua_getglobal(L,name);
    LuaObject value(L,-1);
    lua_pop(L,1);
    return value;
}
void Restore(lua_State* L,const char* name,const LuaObject& saved) {
    if (!saved.Push()) lua_pushnil(L);
    lua_setglobal(L,name);
}
} // namespace

struct LocalOptionsView::Data {
    Services& services;
    GamePauseHost& pause;
    BasicBDFLoadInterface bdf;
    SceneDisplay display;
    SceneRuntime runtime{bdf,display};
    std::unique_ptr<FrontendOptions> local;
    FrontendOptions& panel;
    OptionsMenu& menu;
    LuaObject setValue,showBindings;
    OptionsMenuHost previousHost;
    GameDisplayHost previousDisplay;
    CUserPrefs* previousPrefs;
    bool previousAdapters;
    decltype(FrontendOptions::prepareList) previousList;
    Element *hover=nullptr,*pressed=nullptr;
    int hoverX=-1,hoverY=-1;
    int button=0;

    Data(Services& config,GamePauseHost& owner)
        : services(config),pause(owner),
          local(config.retained?nullptr:std::make_unique<FrontendOptions>(Console::Get())),
          panel(config.retained?*config.retained:*local),menu(panel.menu),
          setValue(Global(config.lua,"UIOptionsSetValue")),showBindings(Global(config.lua,"UIShowKeyBindings")),
          previousHost(std::move(panel.host)),previousDisplay(std::move(panel.display)),
          previousPrefs(panel.windows.primary.prefs),previousAdapters(panel.setup.allowAdapterOptions),
          previousList(std::move(panel.prepareList)) {}

    ~Data() {
        pause.options=nullptr;
        panel.Shutdown();
        Restore(services.lua,"UIOptionsSetValue",setValue);
        Restore(services.lua,"UIShowKeyBindings",showBindings);
        panel.host=std::move(previousHost);
        panel.display=std::move(previousDisplay);
        panel.windows.primary.prefs=previousPrefs;
        panel.setup.allowAdapterOptions=previousAdapters;
        panel.prepareList=std::move(previousList);
    }
    void Initialize() {
        auto* L=services.lua;
        runtime.host.width=services.width;
        runtime.host.height=services.height;
        runtime.host.device=services.device;
        runtime.host.resolve=[](const char* name) {
            auto path=ScenePath(name);
            return DISK_GetFileSystem()->Resolve(path.c_str());
        };
        if (!SoundManager::Get().system) runtime.builtins.play=[](const char*) { return true; };
        runtime.builtins.execute=[](const char*) {};
        SceneScriptHost scripts;
        scripts.state=L;
        runtime.Initialize(scripts);

        // The pause menu shares the title's device and mode list. Only
        // an actual startup override (or a host with no mode provider)
        // should replace the choices with "Command Line Override".
        panel.display={};
        panel.display.user=L;
        panel.display.context=services.context;
        panel.display.reset=previousDisplay.reset;
        panel.windows.primary.prefs=services.preferences;
        panel.setup.allowAdapterOptions=previousAdapters && bool(panel.setup.settings.modes);
        if (local) panel.setup.settings.maxAnisotropy=[this] { return services.maxAnisotropy; };
        panel.prepareList=[this](ListBox& list) {
            if (auto* painter=services.painter; painter && !painter->PrepareList(list))
                throw std::runtime_error(painter->Error());
        };
        auto& actions=panel.host;
        actions={};
        actions.configureScrollbar=previousHost.configureScrollbar;
        actions.scrollRange=previousHost.scrollRange;
        panel.BindScenes(runtime);
        actions.lua=L;
        actions.preferences=services.preferences;
        actions.profileName=GetUserProfileName(L);
        actions.inGame=true;
        // A live title view can switch modes for its paused session too.
        actions.adapterRestricted=previousHost.adapterRestricted || !panel.display.reset;
        actions.pauseBlocked=pause.multiplayer;
        actions.pause=[this](bool value) {
            auto& request=value?pause.pause:pause.resume;
            if (request) request();
        };
        actions.localize=[this](const char* group,const char* key) { return runtime.scripts.Text(key,group); };
        actions.dialog=[this](const DialogRequest& message) { if (pause.dialog) pause.dialog(message); };
        actions.refresh=[this](Element& item) {
            if (item.kind==Kind::Button) {
                SceneButton button;
                button.device=services.device;
                button.textures=&runtime.textures;
                button.Refresh(item);
            }
        };
        actions.listFont=services.listFont;
        actions.viewWidth=services.width;
        actions.viewHeight=services.height;
        panel.Initialize();
        // The generic options owner installs both globals. Keep the local
        // entry point so opening just the layout also updates pause.options.
        Restore(L,"UIShowKeyBindings",showBindings);
        if (!menu.menu || !menu.advanced || !menu.layout)
            throw std::runtime_error("Missing PC options scene");
        if (auto* painter=services.painter) for (auto* scene:display.scenes) {
            if (!painter->PrepareLayers(*scene,L)) throw std::runtime_error(painter->Error());
        }
    }

    Scene* Current() const {
        if (menu.BindingsVisible()) return menu.layout;
        if (!menu.active) return nullptr;
        if (menu.advanced && menu.advanced->visible) return menu.advanced;
        return menu.menu;
    }
    void Reset() {
        if (pressed) pressed->buttonPressed=false;
        if (auto* captured=runtime.host.capture) {
            captured->buttonPressed=false;
            if (captured->kind==Kind::Scroll) captured->style.widget.Scroll().dragging=false;
        }
        runtime.host.capture=nullptr;
        hover=pressed=nullptr;
        button=0;
    }
    void Send(Element* item,const MauiEvent& event) {
        if (!item) return;
        auto* before=Current();
        DispatchListInput(runtime.ticks,*item,event,
            [this](const Element& node) { return panel.List(node); });
        pause.options=Current();
        if (before!=pause.options) Reset();
    }
};

LocalOptionsView::LocalOptionsView()=default;
LocalOptionsView::~LocalOptionsView() {
    if (!pause) return;
    pause->openOptions={};
    data.reset();
    Restore(services.lua,"UIShowKeyBindings",previousBindings);
}

void LocalOptionsView::Resize(int w,int h) {
    services.width=w;
    services.height=h;
    if (!data) return;
    data->panel.host.viewWidth=w;
    data->panel.host.viewHeight=h;
    data->runtime.Resize(w,h);
}

bool LocalOptionsView::Bind(GamePauseHost& owner,Services config) {
    if (pause || owner.openOptions || owner.controller ||
        !config.lua || !config.preferences || !config.context ||
        config.width<=0 || config.height<=0 || (!config.listFont && !config.painter)) return false;
    // A second owner would duplicate the live display command names.
    if (config.retained?config.retained->menu.initialized:Console::Get().Find("SC_PrimaryAdapter")!=nullptr)
        return false;
    pause=&owner;
    services=std::move(config);
    // The shipped F1 action is available before the first Options visit.
    // Keep the three PC scenes lazy until either entry point is used.
    previousBindings=Global(services.lua,"UIShowKeyBindings");
    static constexpr LuaBinding binding{"UIShowKeyBindings","UIShowKeyBindings - Shows the current key bindings.",
                                        ani_lua::Invoke<ShowBindings>};
    RegisterLuaBindings(services.lua,&binding,1,this);
    owner.openOptions=[this] { Open(); };
    return true;
}

void LocalOptionsView::EnsurePanel() {
    if (data) return;
    auto next=std::make_unique<Data>(services,*pause);
    next->Initialize();
    data=std::move(next);
}

int LocalOptionsView::ShowBindings(lua_State* L) {
    auto& view=*static_cast<LocalOptionsView*>(LuaBindingContext(L));
    view.EnsurePanel();
    view.data->Reset();
    view.data->menu.ShowBindings();
    view.pause->options=view.data->Current();
    return 1; // Match OptionsMenuBindings and return the top argument.
}

void LocalOptionsView::Open() {
    EnsurePanel();
    data->Reset();
    data->panel.Show(true);
    pause->options=data->Current();
}

bool LocalOptionsView::Visible() const { return data && data->Current(); }
bool LocalOptionsView::StandaloneBindings() const {
    return data && !data->menu.active && data->menu.BindingsVisible();
}
Element* LocalOptionsView::Find(const char* name) const {
    auto* scene=data?data->Current():nullptr;
    return scene?scene->Find(name):nullptr;
}
Element* LocalOptionsView::Pick(int x,int y) const {
    if (!Visible()) return nullptr;
    // 0x9b74b6 dispatches release to the dragging status bar. Motion
    // (0x9b753b) is picked at the cursor, including outside the bar.
    if (auto* captured=data->runtime.host.capture;captured && captured->kind!=Kind::Bar) return captured;
    return ListBox::InputTarget(data->Current()->Pick(x,y,true));
}

void LocalOptionsView::Pointer(EMauiEventType type,int x,int y,int key,int wheel) {
    if (!Visible()) return;
    auto& d=*data;
    auto* item=type==MET_MouseExit?nullptr:Pick(x,y);
    if (type==MET_WheelRotation && !d.runtime.host.capture)
        item=ListBox::InputTarget(d.Current()->Pick(x,y,false));
    // An extra move after releasing capture bubbles through the arrow and
    // can highlight the row newly scrolled under a stationary pointer.
    if (type==MET_MouseMotion && item && (item->secondary || item->kind==Kind::Bar) && item==d.hover &&
        x==d.hoverX && y==d.hoverY) return;
    d.hoverX=x;
    d.hoverY=y;
    MauiEvent event;
    event.x=float(x);
    event.y=float(y);
    event.keyCode=key;
    event.wheelRotation=wheel;
    event.wheelDelta=120;
    if (item!=d.hover) {
        event.type=MET_MouseExit;
        d.Send(d.hover,event);
        d.hover=item;
        event.type=MET_MouseEnter;
        d.Send(item,event);
    }
    if (type==MET_MouseExit) return;
    event.type=type;
    if (type==MET_ButtonPress || type==MET_ButtonDClick) {
        d.pressed=item;
        d.button=key;
    }
    if (type==MET_ButtonRelease) {
        auto* target=d.runtime.host.capture;
        if (!target && key==d.button && item==d.pressed) target=item;
        // A status bar that never received an inside drag has no release
        // target. PC 0xb25620 keeps its press until its own release arrives.
        if (d.pressed && d.pressed!=target && d.pressed->kind!=Kind::Bar) d.pressed->buttonPressed=false;
        d.pressed=nullptr;
        d.button=0;
        d.Send(target,event);
    } else d.Send(item,event);
}

bool LocalOptionsView::BarPressed() const {
    if (!data) return false;
    const auto* bar=data->runtime.host.capture?data->runtime.host.capture:data->pressed;
    return bar && bar->kind==Kind::Bar;
}

void LocalOptionsView::CancelPointer() {
    if (!data) return;
    if (data->hover) Pointer(MET_MouseExit,-1,-1);
    data->Reset();
}

void LocalOptionsView::Character(int code,int x,int y) {
    auto* item=Pick(x,y);
    if (!item || !data->panel.List(*item)) return;
    MauiEvent event;
    event.type=MET_Char;
    event.keyCode=code;
    data->Send(item,event);
}

void LocalOptionsView::Escape() {
    if (!Visible()) return;
    CancelPointer();
    data->panel.Escape();
    pause->options=data->Current();
}

bool LocalOptionsView::Draw(PrimBatcher& batch,const ScenePainter::State& view,float elapsed) {
    if (!Visible()) return true;
    auto& d=*data;
    d.runtime.ticks.Update(elapsed,&d.runtime.stack);
    auto state=view;
    state.hover=d.hover;
    state.pressed=d.pressed;
    state.list=[&d](const Element& item) { return d.panel.List(item); };
    return services.painter && services.painter->Draw(batch,d.display,0,state);
}
} // namespace Moho::ui
