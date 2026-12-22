#pragma once
#include "FrontendMenuHost.h"

namespace Moho {
enum class LiveMenuAction { Tooltip,Party,Private,Standard,Ranked,Leaderboards,Marketplace,Button };
struct LiveMenuHost : FrontendMenuHost<LiveMenuAction> {
    std::function<void(ui::Element&,bool)> configureWheel;                     // wheel +0x94
};

// The controller scene in the PC build still has a full set of event
// bindings. Its five matchmaking and leaderboard callbacks return false.
class LiveMenu {
public:
    explicit LiveMenu(LiveMenuHost& host) : host(host) {}
    void Initialize();                                                         // 0xc583a0
    void Shutdown();                                                           // 0xc58540
    void Activate(bool);                                                       // 0xc585b0
    void Update() { if (pending) pending=false; }                              // 0xc58af0
    bool Dispatch(LiveMenuAction,const MauiEvent&,ui::Element*);              // 0xc58670..0xc58980

    ui::Scene* menu=nullptr;
    bool active=false,pending=false;
private:
    LiveMenuHost& host;
};
} // namespace Moho
