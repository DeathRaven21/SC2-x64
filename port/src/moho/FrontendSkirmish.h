#pragma once
#include "FrontendHosting.h"
#include "CustomAILobby.h"
#include "CustomAIMenu.h"
#include "FrontendLifecycle.h"
#include "MainMenu.h"
#include "SCGameSessionManager.h"
#include "SkirmishMenu.h"
#include "SkirmishExclusions.h"
#include "UIFrontEnd.h"

namespace Moho {
struct CampaignHost;
class CampaignMenu;
class FrontendFileMenus;
class FrontendOptions;
// The local PC frontend. Its owner supplies the mounted UI, private profile,
// catalog and launch queue. The queue retains a launched manager even after
// these scenes are removed. Configure optional services before Initialize.
class FrontendSkirmish {
public:
    FrontendSkirmish(ui::SceneRuntime&,SessionExit&,CUserPrefs&,lua_State*,
                     SkirmishSetup&,SessionLaunchQueue&);
    ~FrontendSkirmish();
    FrontendSkirmish(const FrontendSkirmish&)=delete;
    FrontendSkirmish& operator=(const FrontendSkirmish&)=delete;

    // The caller keeps both objects alive until Shutdown.
    void BindCampaign(CampaignHost&,CampaignMenu&);
    void BindFiles(FrontendFileMenus&);
    void BindOptions(FrontendOptions&);
    bool Initialize();
    void Shutdown();
    // Dispatch coordinates after hit testing. Scene actions on a list need
    // the current mouse row before their registered callback runs.
    ui::ListBox* List(const ui::Element&);
    bool Dispatch(ui::Element&,const MauiEvent&);
    // For a standalone shell, pump the session and the foreground UI once.
    void Update(float elapsed);

    UIFrontEnd front;
    FrontendHost host;
    MainMenuHost mainHost;
    SkirmishMenuHost setupHost;
    FrontendHostingServices services;
    SCGameSessionHost sessionHost;
    MainMenu main{mainHost};
    SkirmishMenu setup{setupHost};
    SkirmishExclusionsHost exclusionHost;
    SkirmishExclusions exclusions{exclusionHost};
    UICustomAI::Lobby customLobby;
    UICustomAI::Host customHost;
    UICustomAI::Menu customAI{customHost};
    std::function<void()> prepareCustomAI,releaseCustomAI;
    void CloseCustomAI();

private:
    SkirmishSetup& catalog;
    FrontendHosting hosting;
    FrontendLifecycle lifecycle;
    bool initialized=false;
    bool navigationChanged=false;
    FrontendSkirmish* previous=nullptr;
    FrontendFileMenus* fileMenus=nullptr;
    FrontendOptions* options=nullptr;
    static thread_local FrontendSkirmish* current;
    static void MainFrame(float);
    static void SetupFrame(float);
    void RegisterFrame(bool,void(*)(float));
    std::string LastScenario() const;
    void Reload(bool,bool);
    void BindActions();
    void BindExclusions();
    void BindCustomAI();
    void BindSession(SessionLaunchQueue&);
};
} // namespace Moho
