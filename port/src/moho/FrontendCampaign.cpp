#include "FrontendSkirmish.h"
#include "CampaignMenu.h"
#include "UISceneConsole.h"
#include "UISceneRadio.h"
#include <stdexcept>

namespace Moho {
void FrontendSkirmish::BindCampaign(CampaignHost& actions,CampaignMenu& menu) {
    auto& ui=host.runtime;
    actions.lua=host.state;
    actions.controller=host.controller;
    actions.load=mainHost.load;
    actions.remove=mainHost.remove;
    actions.focus=mainHost.focus;
    actions.configureWheel=mainHost.configureWheel;
    actions.currentSession=mainHost.currentSession;
    actions.preference=setupHost.preference;
    actions.preferenceInt=setupHost.preferenceInt;
    actions.refresh=host.refresh;
    actions.check=[&ui](ui::Element& item) {
        ui::SceneRadio radio;
        radio.BindTextures(ui.host.device,&ui.textures);
        // Campaign checks send event 21, even during profile restoration
        // (0xc2f79d and 0xc2fe4d). SelectFaction updates the mission details.
        radio.dispatch=[&ui](ui::Element& e,const MauiEvent& event) {
            return ui.ticks.Dispatch(e,event);
        };
        radio.Select(item,true);
    };
    actions.navigation=mainHost.navigation;
    actions.navigationChanged=&navigationChanged;
    actions.defaultFocus=&front.layer;
    actions.mainMenu=setupHost.mainMenu;
    actions.tooltip=mainHost.localize;
    actions.savedGames=[this](int mode,bool campaign,bool active) {
        if (mainHost.savedGames) mainHost.savedGames(mode,campaign,active);
    };
    actions.bind=[&ui,&menu](const char* name,CampaignAction action) {
        ui.actions.Bind(name,[&menu,action](ui::Element& e,const MauiEvent& event,const std::string& arg) {
            return menu.Dispatch(action,event,&e,arg);
        });
    };
    actions.unbind=mainHost.unbind;
    actions.closeSession=[this](GameSessionManager& session,bool) {
        if (front.sessions->Current()==&session) front.sessions->Reset();
    };
    actions.game.storePreference=setupHost.storePreference;
    actions.game.openSession=[this](const char* name,const char* scenario) -> GameSessionManager* {
        if (!hosting.OpenNamed(name,scenario)) return nullptr;
        return front.sessions->Current();
    };
    actions.game.submitGame=[](GameSessionManager& session,const GSMGameData& game,unsigned id) {
        if (!session.SubmitGame(game,id)) throw std::runtime_error("Campaign game settings rejected");
    };
    actions.game.submitPlayer=[](GameSessionManager& session,const GSMPlayerData& player,unsigned id) {
        if (!session.SubmitPlayer(player,id)) throw std::runtime_error("Campaign player rejected");
    };
    actions.game.start=[](GameSessionManager& session,bool force) {
        std::string reason;
        if (!session.CanLaunch(reason)) throw std::runtime_error(reason);
        return session.Launch(force);
    };
    // The original frontend initializes this scene lazily on first entry.
    host.campaign.BindWindow(menu);
    host.campaign.shutdown=[&menu] { if (menu.initialized) menu.Shutdown(); };
    mainHost.campaign=[this,&actions,&menu](bool show) {
        actions.backdrop=front.rings;
        actions.game.elapsedTicks=services.elapsedTicks;
        menu.Activate(show);
    };
    mainHost.tutorial=[this,&actions,&menu] {
        actions.game.elapsedTicks=services.elapsedTicks;
        menu.StartTutorial();
    };
}
} // namespace Moho
