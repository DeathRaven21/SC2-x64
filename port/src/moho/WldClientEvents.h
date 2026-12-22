#pragma once
#include "ClientManager.h"
#include <functional>

struct lua_State;
namespace Moho {
class UIState;

class CWldUiInterface final : public IClientEvents {
public:
    // Query both UI owners when the main thread runs the event. The player
    // may have gone away while the notification was queued.
    struct Callbacks {
        std::function<lua_State*()> user;
        std::function<UIState*()> playing;
        std::function<void(unsigned,const gpg::MemBuffer<const char>&)> payload;
    };
    CWldUiInterface()=default;
    CWldUiInterface(const CWldUiInterface&)=delete;
    CWldUiInterface& operator=(const CWldUiInterface&)=delete;
    Callbacks& Hooks() { return *mCallbacks; }

    void OnDisconnected(IClient&) override;                                  // 0xa80d70
    void OnEjectRequest(IClient&,IClient&) override {}                         // 0xa80dd0
    void OnPayload(IClient&,const gpg::MemBuffer<const char>&) override;      // 0xa80de0
    void OnGameSpeed(IClient&,int) override;                                  // 0xa80df0
    void OnWait(const ClientWait&) override {}                                // 0xa80e50
    void OnResume() override {}                                               // 0xa80e60
private:
    std::shared_ptr<Callbacks> mCallbacks=std::make_shared<Callbacks>();
};

} // namespace Moho
