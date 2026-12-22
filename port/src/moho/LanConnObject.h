#pragma once
#include "GSMLobby.h"
#include "GSMGameData.h"
#include "NetDatagram.h"
#include "gpg/Time.h"

namespace Moho {
class MessageWaitSet;

class LanConnObject final : public GSMLobby::LANProvider, public INetDatagramHandler {
public:
    using Found=std::function<void(const GSMGameData&)>;
    using Worker=std::function<bool()>;
    using Join=std::function<void()>;
    struct Services {
        std::function<std::unique_ptr<INetDatagramSocket>(unsigned short,INetDatagramHandler&)> open;
        std::function<void(void*,bool)> watch;
        // The worker starts after launch and finishes before its join returns.
        std::function<Join(Worker)> launch;
        std::function<bool(unsigned)> wait;
        // Supply a snapshot available independently of connection shutdown.
        std::function<bool(GSMGameData&)> readGame;
        std::function<unsigned()> mode;
    };
    static Services Transport(NetDatagramHost&,MessageWaitSet&);
    explicit LanConnObject(Services);                                          // 0xaf6730
    ~LanConnObject() override;                                                 // 0xaf6800
    bool StartFind(const void* owner,Found,unsigned gameType);                 // 0xaf6920
    void StopFind();                                                           // 0xaf6a30
    bool StartHost(const GSMGameData&,unsigned flags);                         // 0xaf7a50
    void Begin(const GSMGameData& g,unsigned flags) override { StartHost(g,flags); }
    void Close() override;                                                     // 0xaf7990
    bool Acknowledge() const;                                                 // 0xaf7900, 0xaf7a20
    bool Address(const GSMGameData&,unsigned& ip,unsigned short& port) const;   // 0xaf7930
    void OnDatagram(const NetDatagram&,INetDatagramSocket&,
                    std::uint32_t address,std::uint16_t port) override;        // 0xaf77f0

    enum class State { Idle, Finding, Hosting };
    struct Entry {
        float updated=0;
        GSMGameData game;
    };
    using Games=std::map<std::uint64_t,Entry>;
    Games Snapshot() const;
    State Current() const;
private:
    bool StartListener();                                                      // 0xaf6b40
    void EndFind(std::unique_lock<std::recursive_mutex>&);                       // 0xaf6aa0
    void EndHost(std::unique_lock<std::recursive_mutex>&);                       // 0xaf6c20
    void ReleaseSocket();
    bool Run(bool finding);                                                    // 0xaf6cf0, 0xaf6f10
    void Query(unsigned address,unsigned short port);                          // 0xaf70f0
    void Reply(const NetDatagram&,unsigned address,unsigned short port);        // 0xaf7380
    Services mServices;
    Join mFind;
    bool mFinding=false;
    Join mHost;
    bool mHosting=false;
    mutable std::recursive_mutex mMutex;
    const void* mOwner=nullptr;
    Games mGames;
    gpg::time::Timer mTimer;
    std::unique_ptr<INetDatagramSocket> mSocket;
    unsigned mType=0;
    Found mFound;
    unsigned short mPort=0;
    State mState=State::Idle;
};
} // namespace Moho
