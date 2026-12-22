#pragma once
#include "AsyncThreadedNetworkCall.h"
#include <cstdint>

namespace Moho {
class SteamConnectionMonitor final : public AsyncThreadedNetworkCall {
public:
    struct Services {
        AsyncThreadedNetworkCall::Services worker;
        std::function<void()> runCallbacks;
        std::function<bool()> connected;
        std::function<bool()> initialize;
        std::function<std::uint64_t()> localUser;
        std::function<void()> onConnected;
        std::function<void()> onDisconnected;
    };
    explicit SteamConnectionMonitor(Services);
    ~SteamConnectionMonitor() override;                                       // 0xafb790
private:
    void NameThread() override;                                               // 0xafa830
    void Execute() override;                                                  // 0xafa840
    void Poll() override;                                                     // 0xafa880
    Services mProvider;
};
} // namespace Moho
