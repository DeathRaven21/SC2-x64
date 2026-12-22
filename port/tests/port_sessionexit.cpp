#include "SessionExit.h"
#include "sessionexit_fixture.h"

namespace sessionexit {
using namespace Moho;

struct Native {
    static inline SessionExit* active=nullptr;
    SessionPhase phase;
    SessionExit exit{phase};
    Native() {
        active=&exit;
        exit.close=Closed;
        exit.reset=[this]{ Reset();exit.disconnect=nullptr; };
    }
    void Begin(int state,bool pending,bool connected) {
        phase={state,false,pending};
        exit.disconnect=connected?Disconnected:nullptr;
    }
    static void Nested() {
        std::printf("(%u)",active->Done());
        active->Unsubscribe(First);
        active->Request(-17);
    }
    void Subscribe(SessionExit::Handler handler) { exit.Subscribe(handler); }
    void Unsubscribe(SessionExit::Handler handler) { exit.Unsubscribe(handler); }
    void SubscribeGame(SessionExit::GameHandler fn) { exit.SubscribeGame(fn); }
    void UnsubscribeGame(SessionExit::GameHandler fn) { exit.UnsubscribeGame(fn); }
    SessionExit::GameHandler GameCallback() const { return exit.GameCallback(); }
    U Default() { return exit.Request(); }
    U Request(int reason,bool immediate) { return exit.Request(reason,immediate); }
    bool Pending() const { return exit.Pending(); }
    void Apply() { exit.Apply(); }
    void Show() {
        std::printf(" %d,%d,%d,%u",phase.phase,phase.pendingExit,Pending(),exit.Done());
    }
};
} // namespace sessionexit
int main(int argc,char** argv) { return sessionexit::Run<sessionexit::Native>(argc,argv); }
