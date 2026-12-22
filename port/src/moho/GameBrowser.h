#pragma once
#include "FrontendMenuHost.h"
#include "GameBrowserData.h"

namespace Moho {
namespace ui { struct SceneRadio; }
class GameBrowser;
enum class GameBrowserAction {
    GamerCard,Back,Join,EnterIp,FilterServers,Refresh,TabServers,TabFriends,TabSearch,
    SortGameName,SortMapName,SortPlayers,SortGameType,SelectRow,Connect,Cancel,
    PasswordFilter,RegionFilter,EditFocus,PasswordChar,SearchChar
};

struct GameBrowserHost : FrontendMenuHost<GameBrowserAction> {
    ui::SceneRadio* radio=nullptr;
    std::function<void(ui::Element&,GameBrowser&)> configureScrollbar;
    std::function<void(ui::Element&,const std::array<float,4>&)> scrollbarRange;
    std::function<void()> refreshRows;
};

class GameBrowser : public GameBrowserData {
public:
    explicit GameBrowser(GameBrowserHost& services) : host(services) {}
    void Initialize();                                                        // 0xc4d1e0
    void Shutdown();                                                          // 0xc4da00
    void UpdateTitle();                                                       // 0xc4ea00
    void SetScrollbarRange();                                                 // 0xc51080
    void ScrollLines(float);                                                  // 0xc51630
    void ScrollPages(float);                                                  // 0xc51670
    void ScrollTo(float);                                                     // 0xc516c0
private:
    GameBrowserHost& host;
    void SetScroll(int);
    void Label(const char* control,const char* group,const char* key);
    void Visible(const char* control,bool);
    void Select(ui::Element&,bool checked,bool notify);
};
} // namespace Moho