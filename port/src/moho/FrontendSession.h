#pragma once
#include <memory>
#include <mutex>

class GameSessionManager;
namespace Moho {
class GSMConnection;

// The frontend owns the selected manager. The lobby may have switched to
// another one since it was selected. Host notifications retain no UI owner.
class FrontendSession : public std::enable_shared_from_this<FrontendSession> {
public:
    int sessionResult=0;                                                      // 0x18f609c
    std::recursive_mutex sessionMutex;                                        // 0x18f60a0
    std::shared_ptr<GSMConnection> connection;

    GameSessionManager* Stored() const { return selected; }
    GameSessionManager* Current() const;                                       // 0xc4b130
    void Set(std::shared_ptr<GameSessionManager>);                             // 0xc4b150
    void Close();                                                             // 0xc4b160
    bool Reset();                                                             // 0xc4b180
    void ListenForHost();
    void HostResult(bool success);                                            // 0xc4c4a0
    void CancelHost() { HostResult(false); }                                  // 0xc4c540
private:
    GameSessionManager* selected=nullptr;                                     // 0x18f60b4
    std::shared_ptr<GameSessionManager> owner;
};
} // namespace Moho
