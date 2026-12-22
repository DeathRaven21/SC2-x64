#pragma once
#include "gpg/MemBuffer.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

class GameSessionManager;
namespace Moho {
class CWldUiInterface;
class GSMConnection;
class MainMenu;
class WldSessionUI;
struct GSMUpdateServices;
struct GSMScoreServices;
struct MainMenuHost;
struct UserFrameServices;

// The active manager receives synchronous callbacks while the lobby is locked.
// Host implementations of the optional manager virtuals can vary by session.
class GSMCallbacks {
public:
    explicit GSMCallbacks(std::shared_ptr<GSMConnection>);
    ~GSMCallbacks();
    GSMCallbacks(const GSMCallbacks&)=delete;
    GSMCallbacks& operator=(const GSMCallbacks&)=delete;

    using PayloadData=gpg::MemBuffer<const char>;
    using Names=std::vector<std::string>;
    using Notice=std::function<void(GameSessionManager&)>;
    struct Handlers {
        std::function<void(GameSessionManager&,unsigned)> pendingPlayer;       // 0xadbfc0
        std::function<void(GameSessionManager&,unsigned,const PayloadData&)> payload; // 0xadbfd0
        std::function<void(GameSessionManager&,int,Names)> desync;             // 0xadc2d0
        Notice detected,cleared,dismissed,quit;                                // 0xadb900..0xadb930
    } handlers;

    // Bind after constructing the borrowed hosts. Unbind before releasing
    // them. A later replacement of any individual callback takes precedence.
    void BindMenu(MainMenu&,MainMenuHost&,GSMUpdateServices&);
    void UnbindMenu();
    void BindWorld(CWldUiInterface&,UserFrameServices&,WldSessionUI&);
    void BindScores(UserFrameServices&,std::shared_ptr<const GSMScoreServices>);
    void UnbindWorld();
    bool NoConnector() const;                                                // 0xaf0650
    bool CanAcceptRequest() const;                                           // 0xaf0670
    void HostResult(bool success,unsigned reason) const;                       // 0xaf06a0
    void PendingPlayer(unsigned) const;
    void Payload(unsigned id,const PayloadData&) const;                       // 0xaf1020
    void Desync(int tick,const Names&) const;                                  // 0xaf10a0
    void DisconnectDetected() const;                                         // 0xaf1160
    void DisconnectCleared() const;                                          // 0xaf11d0
    void DisconnectDismissed() const;                                        // 0xaf1240
    void DisconnectQuit() const;                                             // 0xaf12c0

private:
    void Disconnect(const Notice&,void (GameSessionManager::*)()) const;
    struct Wiring;
    std::shared_ptr<GSMConnection> mLink;
    std::unique_ptr<Wiring> mMenu,mWorld,mJoinRequests,mJoinResults;
    bool mAcceptRequests=false;
};
} // namespace Moho
