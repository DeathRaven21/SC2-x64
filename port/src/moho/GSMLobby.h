#pragma once
#include "GSMConnection.h"
#include "GSMPlayerData.h"
#include <cstdint>

namespace Moho {
// The game host supplies the two concrete provider factories. Transport can
// keep the link alive after the host releases the corresponding providers.
class GSMLobby {
public:
    struct SteamProvider {
        virtual ~SteamProvider()=default;
        virtual bool Ready() const=0;
        virtual bool HasProfile() const=0;
        virtual std::string PlayerName() const=0;
        virtual void Begin(const GSMGameData&)=0;
        virtual void Launch()=0;
        virtual void Remove(const GSMPlayerData&)=0;
        virtual void Publish(const GSMGameData&)=0;
        virtual bool Validate(const GSMPlayerData&)=0;
        virtual void Joined(GameSessionManager*)=0;
        virtual void Leave()=0;
        virtual void Close()=0;
        virtual void Shutdown()=0;
    };
    struct LANProvider {
        virtual ~LANProvider()=default;
        virtual void Begin(const GSMGameData&,unsigned flags)=0;
        virtual void Close()=0;
    };
    struct Invitation {                                                      // 0xae5120, 0xae5150
        std::uint64_t id228=0,id230=0;
        unsigned value238=0;
        GSMPlayerData player;
    };
    struct Factories {
        std::function<std::unique_ptr<SteamProvider>()> steam;
        std::function<std::unique_ptr<LANProvider>()> lan;
        using SteamForLink=std::function<std::unique_ptr<SteamProvider>(std::weak_ptr<GSMConnection>)>;
        SteamForLink steamForLink={};
    };

    explicit GSMLobby(Factories);                                           // 0xae4db0, 0x108eb70
    ~GSMLobby();                                                            // 0xae5160, 0x10bedd0
    std::shared_ptr<GSMConnection> Link() const { return mLink; }
    SteamProvider* StartSteam();                                            // 0xae5380
    SteamProvider* Steam() const;                                            // 0xae5420
    bool ReleaseSteam();                                                    // 0xae5430
    LANProvider* StartLAN();                                                // 0xae54d0
    LANProvider* LAN() const;                                                // 0xae5570
    bool ReleaseLAN();                                                      // 0xae55b0
    Invitation& PendingInvite() { return mInvitation; }
    std::string PlayerName() const;                                         // 0xae5650
    // Populate provider slots when the host sets up a lobby or changes
    // providers. Preserve the host's peer table, voice and connector hooks.
    void Bind(GSMConnection::Lobby&) const;

private:
    std::shared_ptr<GSMConnection> mLink;
    Factories mFactories;
    mutable std::recursive_mutex mMutex;
    std::shared_ptr<SteamProvider> mSteam;
    std::shared_ptr<LANProvider> mLAN;
    Invitation mInvitation;
};
} // namespace Moho
