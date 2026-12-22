#pragma once
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>

class GameSessionManager;
struct GSMPlayerData;

namespace Moho {
class CMessage;
// The lobby borrows one game session at a time. Destruction of a stale
// manager must not close a newer host's connection.
class GSMConnection {
public:
    bool Attach(GameSessionManager*);                                         // 0xaea750
    bool HasSession() const;                                                  // 0xaea7f0
    bool IsCurrent(const GameSessionManager*) const;                           // 0xaea870
    bool Detach(GameSessionManager*);                                         // 0xaeaa70
    std::function<void(bool)> close;
    std::function<void()> reset;
    struct Lobby {
        std::map<unsigned,std::set<unsigned>> connections;                   // 0x18f20b4
        std::map<unsigned,std::function<void(const CMessage&)>> recipients;  // 0x18f20a8
        unsigned mode=0;                                                      // 0x18f2070
        std::function<void()> launchProvider;
        unsigned hostId=0;                                                    // 0x18f20e8
    };
    void SetLobby(std::shared_ptr<const Lobby>);
    unsigned Phase() const;
    bool CheckConnections(std::string& reason) const;                         // 0xaebce0
    bool CheckReady(std::string& reason) const;                               // 0xaebf10
    bool CheckFinalized(std::string& reason) const;                           // 0xaec080
    bool CanLaunch(std::string& reason) const;                                // 0xaec1f0
    bool SendMove(const GSMPlayerData&,unsigned char slot);                   // 0xaeb740
    bool SendObserve(const GSMPlayerData&);                                   // 0xaeb8b0
    bool AnnounceLaunch();                                                    // 0xaec610
private:
    bool SendRequest(const GSMPlayerData&,const unsigned char* slot);
    bool CheckPlayers(std::string& reason,bool finalized) const;
    mutable std::recursive_mutex mMutex;
    GameSessionManager* mCurrent=nullptr;                                      // 0x18f2088
    std::shared_ptr<const Lobby> mLobby;
    unsigned mPhase=0;                                                        // 0x18f206c
};
} // namespace Moho
