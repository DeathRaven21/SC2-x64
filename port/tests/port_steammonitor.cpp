#include "SteamConnectionMonitor.h"
#include "steammonitor_fixture.h"
#include "asyncnetwork_native.h"

namespace steammonitor {
struct Native {
    asyncnetwork::Queue queue;
    Moho::SteamConnectionMonitor monitor;
    explicit Native(Trial& t):monitor(Services(t)) {}
    Moho::SteamConnectionMonitor::Services Services(Trial& t) {
        Moho::SteamConnectionMonitor::Services s;
        s.worker=queue.Services();
        s.worker.sleep=[this,&t](U ms) {
            queue.Sleep(ms);
            if (t.tick==t.Count() && monitor.Active()) monitor.Stop();
        };
        s.runCallbacks=[&] { t.Step(); };
        s.connected=[&] { return t.connected; };
        s.initialize=[&] { return t.Init(); };
        s.localUser=[&] { return t.User(); };
        s.onConnected=[&] { t.Change(true); };
        s.onDisconnected=[&] { t.Change(false); };
        return s;
    }
    void Start() { monitor.Start(); }
    void Pump() { queue.Pump();Check(!monitor.Active()); }
};
} // namespace steammonitor
int main(int argc,char** argv) { return steammonitor::Run<steammonitor::Native>(argc,argv); }
