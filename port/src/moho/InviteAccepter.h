#pragma once
#include "AsyncThreadedNetworkCall.h"
#include "FrontendPlayer.h"

struct GSMPlayerData;
namespace Moho {
class SessionExit;
class InviteAccepter final : public AsyncThreadedNetworkCall {
public:
    using Id=std::uint64_t;
    struct Services {
        AsyncThreadedNetworkCall::Services worker;
        SessionExit* exit=nullptr;
        std::function<bool()> canAccept;
        std::function<FrontendPlayer()> local;
        std::function<void(Id,Id,unsigned,const GSMPlayerData&,bool)> queue;
    };
    explicit InviteAccepter(Services);                                        // 0xafef10
    ~InviteAccepter() override;                                               // 0xafbd90
    bool Accept(Id lobby);                                                    // 0xafbc80
    bool Accept(Id sender,Id lobby);                                          // 0xafbcc0
    void SetReady(bool);                                                      // 0xafbd10, 0xafbd50
private:
    bool Busy() const;
    void Begin();                                                             // 0xafbc70
    void NameThread() override;                                               // 0xafba50
    void Execute() override;                                                  // 0xafba60
    void Poll() override;                                                     // 0xafbae0
    void Cancelled() override {}                                              // 0xafbc60
    Services mProvider;
    bool mReady=false;
    std::uint16_t mExitSequence=0;
    Id mLobby=0,mSender=0;
    bool mDirect=false;
};
} // namespace Moho
