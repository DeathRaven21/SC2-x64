#pragma once
#include "Message.h"
#include "GSMPlayerData.h"
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <set>
#include <vector>

class GameSessionManager;

namespace Moho {
class GSMConnection;

// The connector owns the dispatchers and the lobby owns the link. Replies
// during Receive go back to the connection that supplied the message.
class GSMConnectionAdapter final : public IMessageReceiver {
public:
    explicit GSMConnectionAdapter(GSMConnection& link):mLink(link) {}
    void Receive(CMessage&,CMessageDispatcher&) override;                    // 0xaea440
    bool Receive(const CMessage&,INetConnection*);
    struct Hooks {
        std::function<bool()> providerReady;
        // The host owns a newly created session. This adapter only borrows it.
        std::function<GameSessionManager*()> createManager;
        std::function<void(GameSessionManager*)> joinedProvider;
        std::function<void(bool,unsigned,GameSessionManager*)> joinResult;
        std::function<void()> leaveProvider;
        std::function<bool(const GSMPlayerData&)> validate;
        std::function<void(const GSMPlayerData&,INetConnection&)> addVoice;
    } hooks;

    void Reset();
    void BeginJoin(const GSMPlayerData&,bool reportFailure);
    void AddPending(INetConnection&,std::uint64_t timestamp,std::optional<unsigned> id={});
    std::vector<INetConnection*> Pending() const;
    std::optional<std::uint64_t> PendingSince(INetConnection&) const;
    std::optional<unsigned> PendingId(INetConnection&) const;
    std::vector<unsigned> Established() const;
    bool CloseQueued() const;
    GSMPlayerData CopyLocalPlayer() const;
    void WithManager(const std::function<void(GameSessionManager*)>& visit) const;
    void Disconnected(INetConnection&);                                       // 0xaea0a0
    bool Introduce(INetConnection&,bool response);                            // 0xae9e00, 0xae9f50
    bool SendFailure(unsigned id);                                          // 0xae9a10
    bool SendConnections();                                                 // 0xae9b90
    std::set<unsigned> Connections(unsigned id) const;

    struct NetworkTest {
        float duration=0;
        unsigned messagesPerSecond=0;
    };
    void BroadcastNetworkTest();                                             // 0xaf0ae0
    void BeginNetworkTest(float duration,float messagesPerSecond);           // 0xaf0d20
    NetworkTest TestSettings() const;
private:
    friend class GSMConnection;
    std::set<unsigned> RecipientIds() const;
    const GSMPlayerData& LocalPlayer() const;
    bool Joined(const CMessage&,INetConnection&);
    bool Advertised(const CMessage&);
    bool JoinRequest(const CMessage&,INetConnection&);
    bool PendingMessage(const CMessage&,INetConnection&);
    void ErasePending(INetConnection&,bool eraseId);
    void FailedJoin(unsigned);
    void LostConnection(INetConnection&);
    bool PeerMessage(const CMessage&,INetConnection*);
    bool Notice(const CMessage&);
    bool Request(const CMessage&,INetConnection*);
    bool Finalize(const CMessage&,INetConnection*);
    GSMConnection& mLink;
    bool mReportFailure=false;                                               // +0x14
    unsigned mNextPlayerId=1;                                                // +0x8c
    std::list<unsigned> mEstablished;                                         // +0x90
    std::list<INetConnection*> mPending;                                      // +0xac
    std::map<INetConnection*,std::uint64_t> mTimers;                          // +0xb8
    std::map<INetConnection*,unsigned> mIds;                                 // +0xc4
    GSMPlayerData mDummy;                                                    // +0xd0
    GSMPlayerData mJoining;                                                  // +0x174
    NetworkTest mTest;                                                       // +0x21c
    bool mCloseQueued=false;                                                 // +0x224
};
} // namespace Moho
