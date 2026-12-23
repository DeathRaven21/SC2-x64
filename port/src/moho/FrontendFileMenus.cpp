#include "FrontendFileMenus.h"
#include "FrontendSkirmish.h"
#include "MultiplayerResultsMenu.h"
#include "UISceneConsole.h"
#include "UISceneScrollBar.h"

namespace Moho {
FrontendFileMenus::FrontendFileMenus(ui::SceneRuntime& ui,lua_State* state,SessionLaunchQueue& queue,
                                     SpecialFileServices& storage,UIDialog* shared,
                                     SavedGameRequests* requests,ReplayFiles::Account account)
    : runtime(ui),dialog(shared?*shared:localDialog),saved(queue),
      save(saves,state,storage,account),replay(replays,state,storage,queue,std::move(account)) {
    Connect();
    save.Bind(dialog,saved,requests);
    replay.Bind(dialog);
}

FrontendFileMenus::~FrontendFileMenus() { Shutdown(); }

void FrontendFileMenus::Connect() {
    auto& ui=runtime;
    saveHost.navigation=replayHost.navigation=&ui.ticks.navigation;
    dialogHost.load=saveHost.load=replayHost.load=[&ui](const char* key,const char* name) {
        return ui.stack.Load(key,name);
    };
    dialogHost.remove=saveHost.remove=replayHost.remove=[&ui](const char* key) { ui.stack.Remove(key); };
    dialogHost.raise=saveHost.raise=[&ui](ui::Scene* scene) { if (scene) ui.stack.Raise(scene); };
    dialogHost.focused=saveHost.focused=[&ui] { return ui.ticks.focus; };
    dialogHost.focus=saveHost.focus=replayHost.focus=[&ui](ui::Element* item) { ui.ticks.SetFocus(item); };
    saveHost.editFocus=replayHost.editFocus=[&ui](ui::Element& item,bool focus) {
        if (focus) ui.edits.Acquire(item);
        else ui.edits.Release(item);
    };
    saveHost.localize=replayHost.localize=[&ui](const char* group,const char* key) {
        return ui.scripts.Text(key,group);
    };
    save.color=[&ui](const char* key) { return ui.scripts.Color(key); };
    auto bind=[this](const char* name,auto dispatch) {
        auto n=runtime.actions.Size();
        runtime.actions.Bind(name,[dispatch](auto&,const auto& event,const auto&) { return dispatch(event); });
        if (runtime.actions.Size()!=n) bound.emplace(name);
    };
    dialogHost.bind=[this,bind](const char* name,DialogAction action) {
        bind(name,[this,action](const auto& e) { return localDialog.Dispatch(action,e); });
    };
    saveHost.bind=[this,bind](const char* name,SaveLoadAction action) {
        bind(name,[this,action](const auto& e) { return save.input.Dispatch(action,e); });
    };
    replayHost.bind=[this,bind](const char* name,ReplayAction action) {
        bind(name,[this,action](const auto& e) { return replays.Dispatch(action,e); });
    };
    dialogHost.unbind=saveHost.unbind=replayHost.unbind=[this](const char* name) {
        if (bound.erase(name)) runtime.actions.Unbind(name);
    };
}

void FrontendFileMenus::AttachList(ui::Scene* scene,ui::ListBox& list) {
    if (!scene || !list.element) return;
    list.trackHover=list.element->style.list.hover;
    for (auto* item:scene->Layers()) if (item->kind==ui::Kind::Scroll) {
        auto& scrollbar=item->style.widget.Scroll();
        if (scrollbar.target==list.element) scrollbar.Bind(list);
    }
}

ui::ListBox* FrontendFileMenus::List(const ui::Element& item) {
    if (saves.list.element==&item) return &saves.list;
    if (replays.list.element==&item) return &replays.list;
    return nullptr;
}

bool FrontendFileMenus::Dispatch(ui::Element& item,const MauiEvent& event) {
    if (runtime.disabled) return false;
    if (auto* list=List(item)) {
        if (list->Handle(event,runtime.ticks.actions)) return true;
        auto* parent=static_cast<ui::Element*>(item.parent);
        return parent && runtime.ticks.Dispatch(*parent,event);
    }
    return runtime.ticks.Dispatch(item,event);
}

void FrontendFileMenus::InitializeDialog() {
    if (&dialog==&localDialog && !localDialog.Initialized()) localDialog.Initialize();
}

void FrontendFileMenus::OpenSaved(int mode,bool campaign,bool show) {
    if (show) InitializeDialog();
    if (show && !saves.Initialized()) saves.Initialize();
    saves.Open(mode,campaign,show);
    if (show) AttachList(saves.Current(),saves.list);
}

void FrontendFileMenus::OpenReplay(int mode,bool show) {
    if (show) InitializeDialog();
    replays.Open(mode,show);
    if (show) AttachList(replays.Current(),replays.list);
}

void FrontendFileMenus::BindResults(MultiplayerResultsMenu& results) {
    if (!replays.Initialized()) replays.Initialize();
    InitializeDialog();
    binding=std::make_shared<Binding>();
    std::weak_ptr<Binding> owner=binding;
    results.host.replay=replays.Current();
    results.host.replayMenu=[this,owner](int mode,bool show) {
        if (!owner.expired()) OpenReplay(mode,show);
    };
    results.host.dismissDialog=[this,owner] {
        if (!owner.expired() && dialog.IsOpen()) dialog.SetVisible(false);
    };
}

void FrontendFileMenus::CloseDialog() {
    if (&dialog!=&localDialog || !localDialog.Initialized()) return;
    if (localDialog.IsOpen()) localDialog.SetVisible(false);
    auto* tutorial=runtime.stack.Find("tutorial_dialog");
    localDialog.Shutdown();
    // UIDialog only removes the normal alias. A standalone file host owns
    // the extra tutorial scene too, so release it with the file panels.
    if (tutorial) runtime.stack.Remove("tutorial_dialog");
}

void FrontendFileMenus::Shutdown() {
    binding.reset();
    CloseDialog();
    if (saves.Initialized()) {
        if (saves.Active()) saves.Activate(false);
        saves.Shutdown();
    }
    if (replays.Initialized()) replays.Shutdown();
    start.reset();
}

void FrontendSkirmish::BindFiles(FrontendFileMenus& menus) {
    fileMenus=&menus;
    menus.saveHost.controller=menus.replayHost.controller=menus.dialogHost.controller=host.controller;
    menus.saveHost.refresh=host.refresh;
    if (host.localize) menus.saveHost.localize=menus.replayHost.localize=host.localize;
    mainHost.savedGames=[&menus](int mode,bool campaign,bool show) { menus.OpenSaved(mode,campaign,show); };
    mainHost.replays=[&menus](int mode,bool show) { menus.OpenReplay(mode,show); };
    mainHost.resume=[&menus] { menus.save.Continue(); };
    host.saves.initialize=[this,&menus] {
        // A results panel may have already loaded the replay and dialog
        // aliases into this same runtime before returning to the title.
        menus.Shutdown();
        menus.start=std::make_unique<FrontendSaveBinding>(menus.saved,hosting,front,host.exit);
        menus.saves.Initialize();
    };
    host.saves.shutdown=[&menus] {
        if (menus.saves.Active()) menus.saves.Activate(false);
        menus.saves.Shutdown();
        menus.start.reset();
    };
    host.replays.Bind(menus.replays);
    if (&menus.dialog==&menus.localDialog) {
        host.BindDialog(menus.dialog);
        host.dialog.shutdown=[&menus] { menus.CloseDialog(); };
    }
}
} // namespace Moho
