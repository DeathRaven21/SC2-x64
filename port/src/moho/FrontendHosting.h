#pragma once
#include "FrontendPlayer.h"
#include "FrontendSessionArgs.h"
#include "GameSessionManager.h"
#include "SkirmishSetup.h"

namespace Moho {
class UIFrontEnd;
class SessionExit;
namespace ui { struct Element; }

struct FrontendSummaryState {
    bool gameEnded=false;                                                     // 0x18f77c5
    bool pending=false;                                                       // 0x18f785c
};

// The shell retains the catalog and current connection. GameSessionManager
// owns the transport after the factory has built a manager.
struct FrontendHostingServices {
    FrontendPlayer player;
    std::shared_ptr<GameSessionManager::Transport> transport;
    std::function<std::shared_ptr<GameSessionManager>()> create;
    std::function<const SkirmishSetup::Map*()> lastScenario;
    std::function<unsigned()> elapsedTicks;
    std::function<bool(GameSessionManager&,const GSMGameData&,GSMPlayerData&)> begin;
    std::function<void(ui::Element*)> focus;
    bool controller=false;
    std::function<void(bool)> activateMain;
    std::shared_ptr<FrontendSummaryState> summary=std::make_shared<FrontendSummaryState>();
};

class FrontendHosting {
public:
    FrontendHosting(UIFrontEnd&,FrontendHostingServices&);

    bool Begin(const FrontendSessionArgs&,bool multiplayer,const std::string& id,
               const std::string& scenario);                                  // 0xc4bc40
    bool OpenPlatform(const FrontendSessionArgs&,bool multiplayer,const std::string& id,
                      const std::string& scenario);                           // 0xc4b1c0
    bool OpenLAN(const std::string& id,const std::string& scenario);          // 0xc4b2e0
    bool OpenNamed(const std::string& id,const std::string& scenario);        // 0xc4b4a0
    bool OpenSinglePlayer(const std::string& id,const std::string& scenario); // 0xc4bac0
    bool OpenSession(const FrontendSessionArgs&,int mode);                     // 0xc4bff0
    bool StartPrepared(SessionExit&,std::shared_ptr<GameSessionManager>);      // 0xc4b5d0
    bool StartOffline(SessionExit&,const std::string& id,const std::string& scenario,
                      std::shared_ptr<GameSessionManager> manager={});         // 0xc4b710
private:
    bool Launch(std::shared_ptr<GameSessionManager>,unsigned flags);
    UIFrontEnd& front;
    FrontendHostingServices& host;
    unsigned Ticks() const;
    void Configure(GSMGameData&,const FrontendSessionArgs&,bool multiplayer,
                   const std::string& id,const std::string& scenario);
    void LocalPlayer(GSMPlayerData&);
    std::shared_ptr<GameSessionManager> Create();
};
} // namespace Moho
