#pragma once
#include "FrontendMenuHost.h"
#include "GameBrowserData.h"
#include "SkirmishSetup.h"
#include <memory>

struct lua_State;
class GameSessionManager;
namespace Moho {
namespace ui { struct SceneRadio; struct SceneCheckbox; }
struct FrontendPlayer;
class FrontendSession;
struct DialogRequest;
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
    std::function<void(ui::Element&,const char*)> setImage;
    lua_State* state=nullptr;
    std::function<unsigned()> onlinePlayers;
    std::function<float(const std::string&,const char*)> width;
    ui::SceneCheckbox* checkbox=nullptr;
    const bool* dlcEnabled=nullptr;
    const FrontendPlayer* player=nullptr;
    const std::vector<SkirmishSetup::Map>* catalog=nullptr;
    std::function<void()> activateMods;
    std::function<void(bool,bool)> loadSetup;
    std::function<bool(std::uint64_t)> hasAvatar;
    std::function<void(ui::Element&)> applyAvatar;
    std::function<void()> clearQuery,stopFind,stopLan,releaseInput;
    std::function<void(const std::string&)> addQuery;
    std::function<void(GameBrowserData&,int,unsigned,bool,bool)> beginFind;
    std::function<void()> closeDialog,resetSession;
    std::function<void(const DialogRequest&)> dialog;
    std::function<void(int,bool)> skirmish;
    FrontendSession* sessions=nullptr;
    std::function<std::shared_ptr<GameSessionManager>()> createManager;
    std::function<bool()> dialogOpen;
    std::function<void()> gamerCard;
    std::function<ui::Element*()> editFocus;
    std::function<void(ui::Element&)> acquireEdit,selectAll;
    std::function<void(ui::Element&,const std::string&)> setEdit;
};

class GameBrowser : public GameBrowserData {
public:
    explicit GameBrowser(GameBrowserHost& services) : host(services) {}
    ~GameBrowser();
    void Initialize();                                                        // 0xc4d1e0
    void Shutdown();                                                          // 0xc4da00
    void Activate(bool);                                                      // 0xc4db10
    void Open(int type,bool show) { mode=type; Activate(show); }              // 0xc4e040,0xc4e060
    void Update();                                                            // 0xc4e080
    void FindByName();                                                        // 0xc4e8b0
    void CancelJoin();                                                        // 0xc51110
    void Join();                                                              // 0xc51150
    void BeginJoin();                                                         // 0xc51240
    void ConfirmPassword();                                                   // 0xc51470
    void HidePassword();                                                      // 0xc515d0
    bool Dispatch(GameBrowserAction,const MauiEvent&,ui::Element*,const std::string&);
    void UpdateTitle();                                                       // 0xc4ea00
    void SetScrollbarRange();                                                 // 0xc51080
    void ScrollLines(float);                                                  // 0xc51630
    void ScrollPages(float);                                                  // 0xc51670
    void ScrollTo(float);                                                     // 0xc516c0
    void Refresh();                                                            // 0xc4fee0
    void Collect(List&);                                                       // 0xc4fb90
    void SortGames(List&);                                                     // 0xc4fd20
private:
    GameBrowserHost& host;
    struct CallbackTarget;
    std::shared_ptr<CallbackTarget> callbacks;
    void Acquire(ui::Element&);
    void SelectPassword();
    void SearchTab(bool copyText);
    void Reload();
    void ResetSession();
    void InvalidateRows();
    void ClearLists();
    void RequestLists(bool named);
    void Joined();
    void Check(ui::Element&,bool checked);
    void ClearSelection();
    void SetScroll(int);
    void Truncated(ui::Element&,const std::string&);
    void Label(const char* control,const char* group,const char* key);
    void Visible(const char* control,bool);
    void Select(ui::Element&,bool checked,bool notify);
};
} // namespace Moho