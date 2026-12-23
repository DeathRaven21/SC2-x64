#include "FrontendSkirmish.h"
#include "FrontendMods.h"
#include "FrontendFileMenus.h"
#include "FrontendOptions.h"
#include "GSMConnection.h"
#include "UISceneConsole.h"
#include "UISceneButton.h"
#include "UISceneCheckbox.h"
#include "UISceneRadio.h"
#include "UISceneRadial.h"
#include "UISceneScrollBar.h"
#include "UISceneSlice.h"
#include "UIStatusBar.h"
#include "UserPrefs.h"

namespace Moho {
thread_local FrontendSkirmish* FrontendSkirmish::current=nullptr;

FrontendSkirmish::FrontendSkirmish(ui::SceneRuntime& runtime,SessionExit& exit,CUserPrefs& prefs,
                                   lua_State* state,SkirmishSetup& maps,SessionLaunchQueue& queue)
    : host(runtime,exit,prefs,state),catalog(maps),hosting(front,services),lifecycle(front,host) {
    host.BindMain(main);
    host.BindSkirmish(setup);
    BindActions();
    BindSession(queue);
    BindExclusions();
    BindCustomAI();
}

FrontendSkirmish::~FrontendSkirmish() { Shutdown(); }

void FrontendSkirmish::RegisterFrame(bool start,void(*callback)(float)) {
    auto& ticks=host.runtime.ticks;
    if (start) ticks.Register(callback);
    else ticks.Unregister(callback);
}
void FrontendSkirmish::MainFrame(float) {
    if (current) current->main.Update();
}
void FrontendSkirmish::SetupFrame(float elapsed) {
    if (current) current->setup.Update(elapsed);
}

void FrontendSkirmish::BindActions() {
    auto& ui=host.runtime;
    setupHost.prepare=[&ui](const char* path) { ui.textures.Load(ui.host.device,path); };
    host.refresh=setupHost.refresh=[&ui](ui::Element& item) {
        if (item.kind==ui::Kind::Button) {
            ui::SceneButton button;
            button.device=ui.host.device;
            button.textures=&ui.textures;
            button.Refresh(item);
        } else if (item.kind==ui::Kind::Checkbox) {
            ui::SceneCheckbox checkbox;
            checkbox.device=ui.host.device;
            checkbox.textures=&ui.textures;
            checkbox.Refresh(item);
        } else if (item.kind==ui::Kind::Toggle) {
            ui::SceneRadio radio;
            radio.BindTextures(ui.host.device,&ui.textures);
            radio.Refresh(item);
        } else if (item.kind==ui::Kind::Scroll)
            item.style.widget.Scroll().Refresh(item,ui.host.device,&ui.textures);
        else if (item.kind==ui::Kind::Bar)
            ui::UIStatusBar::Refresh(item,ui.host.device,&ui.textures);
        else if (ui::SceneSlice::Count(item.kind))
            item.style.widget.Slice().Refresh(item,ui.host.device,&ui.textures);
        else if (item.kind==ui::Kind::Image)
            item.style.image.Refresh(item,ui.host.device,&ui.textures,
                                      unsigned(ui.host.width),unsigned(ui.host.height));
    };
    mainHost.configureWheel=[](ui::Element& wheel,int count) {
        if (wheel.kind==ui::Kind::Radial) wheel.style.widget.Radial().sectors=count;
    };
    mainHost.lua=setupHost.lua=host.state;
    mainHost.navigation=setupHost.navigation=&ui.ticks.navigation;
    setupHost.navigationChanged=&navigationChanged;
    mainHost.dlcEnabled=setupHost.dlcEnabled=&front.dlcEnabled;
    mainHost.catalog=setupHost.catalog=&catalog;
    mainHost.lastScenario=setupHost.lastScenario=[this] { return LastScenario(); };
    mainHost.loadSetup=setupHost.loadSetup=[this](bool a,bool b) { Reload(a,b); };
    mainHost.load=setupHost.load=[&ui](const char* alias,const char* file) { return ui.stack.Load(alias,file); };
    mainHost.remove=setupHost.remove=[&ui](const char* alias) { ui.stack.Remove(alias); };
    mainHost.localize=setupHost.localize=[this](const char* group,const char* key) {
        return host.localize?host.localize(group,key):host.runtime.scripts.Text(key,group);
    };
    mainHost.focus=setupHost.focus=[&ui](ui::Element* e) { ui.ticks.SetFocus(e); };
    mainHost.bind=[this](const char* key,MainMenuAction action) {
        host.runtime.actions.Bind(key,[this,action](auto& item,const auto& event,const auto& arg) {
            return main.Dispatch(action,event,&item,arg);
        });
    };
    setupHost.bind=[this](const char* key,SkirmishAction action) {
        host.runtime.actions.Bind(key,[this,action](auto& item,const auto& event,const auto& arg) {
            return setup.Dispatch(action,item,event,arg);
        });
    };
    mainHost.unbind=setupHost.unbind=[&ui](const char* key) { ui.actions.Unbind(key); };
    mainHost.frameUpdates=[this](bool active) { RegisterFrame(active,MainFrame); };
    setupHost.frameUpdates=[this](bool active) { RegisterFrame(active,SetupFrame); };
    setupHost.mainMenu=[this](bool show) { main.Activate(show); };
    mainHost.skirmish=[this](int mode,bool extra) {
        setupHost.backdrop=front.rings;
        setup.SetSession(front.sessions->Current());
        customLobby.session=setupHost.session;
        setup.Open(mode,extra);
        if (setup.menu) for (auto* item:setup.menu->Layers()) {
            if (item->kind!=ui::Kind::Scroll) continue;
            auto& bar=item->style.widget.Scroll();
            if (auto* list=bar.target?List(*bar.target):nullptr) bar.Bind(*list);
        }
    };
    mainHost.activateMods=[this] { LoadOfficialSessionMods(host.state); };
    mainHost.setDLC=[this](bool value) {
        if (host.dlcAvailable)
            SessionModSettings{front.dlcEnabled,setup.changed}.SetEnabled(host.preferences,host.state,value);
    };
    auto& prefs=host.preferences;
    setupHost.preferenceInt=[&prefs](const char* key,int fallback) { return prefs.ReadInt(key,fallback); };
    setupHost.preferenceText=[&prefs](const char* key,const char* fallback) { return prefs.ReadString(key,fallback); };
    setupHost.preference=[&prefs](const char* key) { return prefs.Read(key); };
    setupHost.storePreference=[&prefs](const char* key,const LuaObject& value) { prefs.WriteObject(key,value); };
}

void FrontendSkirmish::BindExclusions() {
    auto& menu=exclusionHost;
    menu.lua=host.state;
    menu.multiplayer=&setup.multiplayer;
    menu.load=setupHost.load;
    menu.remove=setupHost.remove;
    menu.unbind=setupHost.unbind;
    menu.focus=setupHost.focus;
    menu.localize=setupHost.localize;
    menu.refresh=setupHost.refresh;
    menu.bind=[this](const char* key,ExclusionAction action) {
        host.runtime.actions.Bind(key,[this,action](auto&,const auto& event,const auto& argument) {
            if (!exclusions.active || exclusionHost.session!=front.sessions->Current()) return false;
            return exclusions.Dispatch(action,event,argument.c_str());
        });
    };
    menu.submitGame=[this](const GSMGameData& game,unsigned player) {
        auto* manager=front.sessions->Current();
        if (!manager || manager!=exclusionHost.session || manager!=setupHost.session) return;
        if (setupHost.submitGame) setupHost.submitGame(game,player);
        else manager->SubmitGame(game,player);
    };
    menu.refreshOptions=[this] { setup.ShowExclusionsMark(); };
    setupHost.openExclusions=[this] {
        auto* manager=front.sessions->Current();
        if (!setup.active || !manager || manager!=setupHost.session || exclusions.active) return;
        if (!exclusions.initialized) exclusions.Initialize();
        if (!exclusions.menu) return;
        // Reopening skirmish creates a new session but reuses the PC scene.
        exclusionHost.session=manager;
        host.runtime.stack.Raise(exclusions.menu);
        exclusions.Activate(true);
    };
    setupHost.exclusionsVisible=[this] { return exclusions.active; };
    setupHost.closeExclusions=[this] {
        if (exclusions.active) exclusions.Activate(false);
        exclusionHost.session=nullptr;
    };
    host.exclusions.shutdown=[this] {
        setupHost.closeExclusions();
        if (exclusions.initialized) exclusions.Shutdown();
        exclusions.menu=nullptr;
    };
}

void FrontendSkirmish::BindSession(SessionLaunchQueue& queue) {
    services.player.prefs=&host.preferences;
    services.lastScenario=[this] { return catalog.LastScenario(LastScenario()); };
    services.transport->queue=&queue;
    services.transport->userLua=host.state;
    sessionHost.lua=host.state;
    sessionHost.preferences=&host.preferences;
    services.create=[this] { return SCGameSessionManager::Create(sessionHost); };
    setupHost.SetConnection(front.sessions->connection);
    mainHost.openSession=[this](const FrontendSessionArgs& args,int mode) {
        return hosting.OpenSession(args,mode);
    };
    mainHost.closeSession=[this] {
        CloseCustomAI();
        customLobby.session=nullptr;
        setupHost.closeExclusions();
        setupHost.session=nullptr;
        front.sessions->Reset();
    };
    mainHost.session=&setupHost.session;
    mainHost.currentSession=setupHost.currentSession=[this](const GameSessionManager* session) {
        return session && front.sessions->Current()==session;
    };
    mainHost.skirmishRefreshMap=&setup.refreshMap;
    mainHost.skirmishRefreshSlots=&setup.refreshSlots;
}

std::string FrontendSkirmish::LastScenario() const {
    auto& prefs=host.preferences;
    auto index=std::to_string(prefs.ReadInt("profile.current",0));
    return prefs.ReadString("profile.profiles."+index+".options.LastScenario",{});
}

void FrontendSkirmish::Reload(bool,bool includePacks) {
    // Only the mounted, available maps belong in the local list. The
    // catalog owns the current map pointer and replacing it invalidates it.
    setup.map=nullptr;
    if (includePacks && host.dlcAvailable && setupHost.hasMapPack)
        catalog.LoadWithPacks(host.state,setupHost.hasMapPack);
    else catalog.Load(host.state);
    mainHost.catalogReady=true;
}

ui::ListBox* FrontendSkirmish::List(const ui::Element& target) {
    if (target.kind!=ui::Kind::List) return nullptr;
    if (fileMenus) {
        if (auto* list=fileMenus->List(target)) return list;
    }
    if (options) {
        if (auto* list=options->List(target)) return list;
    }
    if (!setup.active) return nullptr;
    if (customAI.open && customAI.dropdown==&target) return &customAI.list;
    for (auto* list:{&setup.mapList,&setup.optionList,&setup.playerList}) {
        if (list->element==&target) {
            list->trackHover=target.style.list.hover;
            return list;
        }
    }
    return nullptr;
}

bool FrontendSkirmish::Dispatch(ui::Element& target,const MauiEvent& event) {
    auto& ui=host.runtime;
    if (!initialized || ui.disabled) return false;
    if (auto* list=List(target)) {
        if (list->Handle(event,ui.ticks.actions)) return true;
        auto* parent=static_cast<ui::Element*>(target.parent);
        return parent && ui.ticks.Dispatch(*parent,event);
    }
    return ui.ticks.Dispatch(target,event);
}

void FrontendSkirmish::Update(float elapsed) {
    if (!initialized) return;
    if (auto* currentSession=front.sessions->Current()) {
        // A manager notification can transfer ownership to the launch queue
        // or remove this session from the active frontend.
        auto keep=currentSession->shared_from_this();
        keep->SessionUpdate(elapsed);
    }
    auto& ui=host.runtime;
    ui.ticks.Update(elapsed,&ui.stack);
}

bool FrontendSkirmish::Initialize() {
    if (initialized) return true;
    previous=current;
    current=this;
    initialized=true;
    auto& ui=host.runtime;
    mainHost.dlcAvailable=host.dlcAvailable;
    mainHost.catalogReady=!catalog.Maps().empty();
    setupHost.textures=&ui.textures;
    setupHost.device=ui.host.device;
    setupHost.viewWidth=ui.host.width;
    setupHost.viewHeight=ui.host.height;
    try {
        lifecycle.Initialize();
        if (main.menu && setup.menu) {
            front.SetActive(true);
            return true;
        }
    } catch (...) {
        Shutdown();
        throw;
    }
    Shutdown();
    return false;
}

void FrontendSkirmish::Shutdown() {
    if (!initialized) return;
    CloseCustomAI();
    if (setup.active) setup.Close();
    if (main.active) main.Activate(false);
    lifecycle.Shutdown();
    front.SetActive(false);
    setupHost.session=nullptr;
    front.sessions->Close();
    // Unlink even if a replacement frontend was already opened.
    auto** link=&current;
    while (*link && *link!=this) link=&(*link)->previous;
    if (*link) *link=previous;
    previous=nullptr;
    initialized=false;
}
} // namespace Moho
