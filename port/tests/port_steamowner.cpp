#include "steamowner_native.h"

namespace steamowner {
struct Native : Runtime {
    SteamConnObject conn;
    explicit Native(Trial& trial):Runtime(trial),conn(Services()) {}
    SteamConnObject::Services Services() {
        auto s=Runtime::Services();
        s.language=[this] { return t.Language(); };
        s.overlay=s.overlayWeb=Trial::Overlay;
        s.overlayUser=Trial::UserOverlay;
        return s;
    }
    void Overlay(Id id) {
        conn.Overlay("");
        conn.Overlay("community");
        conn.Leaderboards();
        conn.Chat();
        conn.ShowProfile(id);
    }
    void Show() {
        Check(conn.Acknowledge() && !conn.InGame());
        auto name=conn.PlayerName(),id=conn.LocalIdText();
        std::printf(" state%u.%u.%llx.%s.%s",U(conn.Connected()),U(conn.HasDLC1()),
                    Wide(conn.CreatedAt()),name.c_str(),id.c_str());
    }
    void Ready(bool ready) { conn.SetInviteReady(ready); }
    void Close() { conn.Close(); }
    void Disconnect() { conn.OnDisconnected(); }
    void Connect() { conn.OnConnected(); }
};
} // namespace steamowner
int main(int argc,char** argv) { return steamowner::Run<steamowner::Native>(argc,argv); }
