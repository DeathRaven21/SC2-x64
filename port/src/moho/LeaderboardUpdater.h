#pragma once
#include "AsyncThreadedNetworkCall.h"

namespace Moho {
// The PC leaderboard task changes its poll period, then completes at
// the next poll. It does not query a provider or populate the row vector.
class LeaderboardUpdater final : public AsyncThreadedNetworkCall {
public:
    explicit LeaderboardUpdater(Services={});                                 // 0xc56000
    ~LeaderboardUpdater() override;                                            // 0xc56050,0xc57ee0
    void Reset();                                                             // 0xc57d90
    bool Running() const;                                                     // 0xc57e00
    bool Complete() const;                                                    // 0xc57e70
private:
    void Execute() override;                                                  // 0xc57ca0
    void Poll() override;                                                     // 0xc57d10
    void Cancelled() override;                                                // 0xc57f30
    void NameThread() override;                                               // 0xc57d80
};
} // namespace Moho