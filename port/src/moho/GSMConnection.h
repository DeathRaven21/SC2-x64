#pragma once
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

class GameSessionManager;
struct GSMPlayerData;
struct GSMGameData;

namespace Moho {
class CMessage;
class INetConnector;
class INetConnection;
class IClientManager;
class GSMConnectionAdapter;
struct NetConnectorFactory;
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
        std::function<void(const GSMGameData&,unsigned)> beginLAN;
        bool udpProvider=false;
        std::function<void(const GSMGameData&)> beginSteam;
        std::shared_ptr<NetConnectorFactory> factory;
        std::function<void(const GSMPlayerData&)> removeProvider;
        std::function<void(unsigned)> removeVoice;
        std::function<void(const GSMGameData&)> publishProvider;
    };
    // Connectors own the concrete endpoints. A null peer removes the mapping.
    GSMConnectionAdapter& Adapter();
    std::unique_ptr<IClientManager> CreateClients(const GSMPlayerData& local,int speed,
        bool allowChanges,const std::vector<GSMPlayerData>& remote);          // 0xaee690
    using Peers=std::map<unsigned,INetConnection*>;
    void SetPeer(unsigned id,INetConnection*);
    INetConnection* Peer(unsigned id) const;
    Peers PeerSnapshot() const;
    bool SendTo(unsigned id,const CMessage&) const;
    void Broadcast(const CMessage&) const;
    bool Remove(const GSMPlayerData&,unsigned reason);                         // 0xaeb360
    bool SendTrim(const GSMPlayerData&);                                      // 0xaeb5f0
    bool SendPlayer(const GSMPlayerData&,unsigned source);                    // 0xaeb9f0
    bool Publish(const GSMGameData&);                                        // 0xaee4c0
    bool SendGame(const GSMGameData&,unsigned source);                        // 0xaebb60
    void SetLobby(std::shared_ptr<const Lobby>);
    unsigned Phase() const;
    unsigned Mode() const;
    void SetMode(unsigned requested,bool platform);                           // 0xaeeb20
    bool Start(const GSMGameData&,unsigned flags);                           // 0xaeab30
    std::weak_ptr<INetConnector> Connector() const;
    bool CheckConnections(std::string& reason) const;                         // 0xaebce0
    bool CheckReady(std::string& reason) const;                               // 0xaebf10
    bool CheckFinalized(std::string& reason) const;                           // 0xaec080
    bool CanLaunch(std::string& reason) const;                                // 0xaec1f0
    bool SendMove(const GSMPlayerData&,unsigned char slot);                   // 0xaeb740
    bool SendObserve(const GSMPlayerData&);                                   // 0xaeb8b0
    bool AnnounceLaunch();                                                    // 0xaec610
private:
    friend class GSMConnectionAdapter;
    bool OpenSteamConnector(const GSMGameData&);                             // 0xaeed50
    bool SendRequest(const GSMPlayerData&,unsigned char type,const void*,unsigned);
    bool CheckPlayers(std::string& reason,bool finalized) const;
    mutable std::recursive_mutex mMutex;
    GameSessionManager* mCurrent=nullptr;                                      // 0x18f2088
    std::shared_ptr<const Lobby> mLobby;
    unsigned mPhase=0;                                                        // 0x18f206c
    std::weak_ptr<INetConnector> mConnector;                                  // 0x18f208c
    Peers mPeers;                                                             // 0x18f20a8
    std::shared_ptr<GSMConnectionAdapter> mAdapter;
};
} // namespace Moho
