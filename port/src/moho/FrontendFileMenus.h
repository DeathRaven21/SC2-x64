#pragma once
#include "FrontendSaveBinding.h"
#include "ReplayManager.h"
#include "SaveLoadManager.h"
#include <set>

namespace Moho {
class FrontendSkirmish;
class MultiplayerResultsMenu;
namespace ui { class SceneRuntime; }

// The title screen and the game share the same file services and launch
// queue. A running game can supply its own dialog and save request handler.
class FrontendFileMenus {
    friend class FrontendSkirmish;
    ui::SceneRuntime& runtime;
    std::unique_ptr<FrontendSaveBinding> start;
    std::set<std::string> bound;
    DialogHost dialogHost;
    UIDialog localDialog{dialogHost};
    UIDialog& dialog;
    struct Binding {};
    std::shared_ptr<Binding> binding;
    void Connect();
    void InitializeDialog();
    void AttachList(ui::Scene*,ui::ListBox&);
    void CloseDialog();
public:
    FrontendFileMenus(ui::SceneRuntime&,lua_State*,SessionLaunchQueue&,SpecialFileServices&,
                      UIDialog* shared=nullptr,SavedGameRequests* requests=nullptr,
                      ReplayFiles::Account account={});
    ~FrontendFileMenus();
    FrontendFileMenus(const FrontendFileMenus&)=delete;
    FrontendFileMenus& operator=(const FrontendFileMenus&)=delete;
    void OpenSaved(int mode,bool campaign,bool show=true);
    void OpenReplay(int mode,bool show=true);
    // Attach before the results panel initializes. Keep the file menus
    // alive through the panel shutdown so its borrowed replay scene is valid.
    void BindResults(MultiplayerResultsMenu&);
    bool Dispatch(ui::Element&,const MauiEvent&);
    ui::ListBox* List(const ui::Element&);
    void Shutdown();

    SavedGameSession saved;
    SaveLoadMenuHost saveHost;
    ReplayMenuHost replayHost;
    SaveLoadMenu saves{saveHost};
    ReplayMenu replays{replayHost};
    SaveLoadManager save;
    ReplayManager replay;
    UIDialog& Dialog() const { return dialog; }
};
} // namespace Moho
