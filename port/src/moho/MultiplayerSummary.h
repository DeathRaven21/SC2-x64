#pragma once
#include "ArmyScore.h"
#include "FrontendMenuHost.h"
#include "MultiplayerAvatar.h"
#include "SteamMatchStats.h"
#include "UISceneRadio.h"
#include "UIClock.h"
#include <array>
#include <memory>

struct GSMGameData;
struct lua_State;
class GameSessionManager;
namespace Moho {
namespace ui { class ScenePainter; }
struct FrontendPlayer;
struct FrontendSummaryState;
struct SCGameSessionServices;

enum class SummaryAction {
    QuitToMenu,ViewLeaderboard,SaveReplay,SwitchCategory,SubmitChat,Analog,Button,SelectPlayer
};

struct MultiplayerSummaryHost : FrontendMenuHost<SummaryAction> {
    std::shared_ptr<FrontendSummaryState> events;
    SCGameSessionServices* services=nullptr;
    ui::Scene* replay=nullptr;
    std::function<void(ui::Scene*)> raise;
    std::function<void()> showSummary;
    std::function<bool(SteamRatingReport&)> rating;
    std::function<void(ui::Element&,const std::string&)> setText;
    ui::SceneRadio radio;
    bool hasSession=false,pauseBlocked=false;
    std::function<void(bool)> activate;
    std::function<void(int,bool)> requestExit,replayMenu;
    std::function<void()> pause,submitChat;
    std::function<void(GSMGameData&)> readGame;
    std::function<void(std::uint64_t)> profile;
    std::function<void(int)> showCategory;
    std::function<void()> showStatistic;
    const GameSessionManager* session=nullptr;
    lua_State* lua=nullptr;
    const FrontendPlayer* platform=nullptr;
    MultiplayerAvatar avatar;
    const ui::ScenePainter* painter=nullptr;
    std::function<unsigned(const char*)> color;
    UIClock clock;
    lua_State* scenarioLua=nullptr;
    std::function<void()> hideHud,dismissDialog,stopVibration;
    std::function<void(const char*)> command;
    std::function<ui::Element*()> focused;
    std::function<void(bool)> cursor;
};

// The three detail tables own their keys and values. Only the source
// counters point into the summary's own snapshot of the completed game.
struct SummaryPlayer {                                                        // 0xca5120
    SummaryPlayer()=default;
    SummaryPlayer(const SummaryPlayer&);                                       // 0xca7420
    SummaryPlayer& operator=(const SummaryPlayer&)=default;
    bool operator()(const SummaryPlayer*,const SummaryPlayer*) const;           // 0xca5630
    void Sort(std::vector<SummaryPlayer*>&) const;                             // 0xcb0980

    void Categorize(std::map<std::string,int>);                               // 0xca5210
    unsigned slot=0;
    std::string name;
    bool field20=false;
    unsigned factionIndex=0;                                                 // +0x24
    std::string faction,flag;
    int colorIndex=-1;                                                       // +0x60
    float score=-1;
    int team=1;
    ArmyScore* counters=nullptr;
    std::array<ArmyScore,3> detail;
};

void SortSummaryColumn(std::vector<ui::Element*>&,int budget);                 // 0xcb12e0

class MultiplayerSummary {
    MultiplayerSummaryHost& host;
    ui::Scene* scene=nullptr;
    bool visible=false;
    std::string platform="pc";
    std::array<ui::Element*,4> tabs{},selected{},groups{};
    ui::Element *prompt=nullptr,*previousFocus=nullptr;
    std::array<ui::Element*,8> ranks{};

    void SetText(ui::Element*,const std::string&);
    void Rating();
    ui::Element* Find(const std::string&) const;
    std::string Localized(const std::string&) const;
    void Image(ui::Element*,const std::string&);
    void MapAndTime(const GSMGameData&);
    void ShowPlayer(SummaryPlayer&,int,const std::string&);                    // 0xca83d0
    void Statistic(const SummaryPlayer&,int,int);
    bool ReadGame(GSMGameData&) const;
    void SetVisible(bool);
    void MoveTab(bool);                                                       // 0xcab4e0, 0xcab530
    void MoveStat(bool);                                                      // 0xcab490
    void MovePlayer(ui::Element*);                                            // 0xcab5a0
    void ViewPlayer(int row);                                                 // 0xcabd70
    void Analog(const MauiEvent&);                                            // 0xcac190
    void Button(const MauiEvent&);                                            // 0xcac2c0
    void Quit();
public:
    explicit MultiplayerSummary(MultiplayerSummaryHost& h):host(h) {}          // 0xca56d0
    MultiplayerSummary(const MultiplayerSummary&)=delete;
    MultiplayerSummary& operator=(const MultiplayerSummary&)=delete;
    SummaryPlayer player;
    std::vector<SummaryPlayer*> winners,losers,players;
    ArmyScoreTable scores;
    std::map<int,SummaryPlayer> byArmy;
    std::map<std::string,int> categories;
    unsigned first=0,limit=0,current=0,tab=0;
    bool localWon=false,populated=false;
    unsigned survivor=0;
    int category=0,statCount=0,stat=0;
    std::map<unsigned,bool> profiles;

    void CopyScores(ArmyScoreTable);                                          // 0xca7cc0
    void Populate();                                                          // 0xca6c60
    void RefreshPlayers();                                                    // 0xca7d80
    void ShowOverview();                                                      // 0xcaa130
    void ShowDetails(int);                                                    // 0xca8da0
    void ShowStatistic();                                                     // 0xca9cf0
    void Initialize();                                                        // 0xca5b70
    void Activate(bool);                                                      // 0xca5f60
    void Shutdown();                                                          // 0xca5ef0
    void Switch(ui::Element&);                                                // 0xcab3d0
    bool Dispatch(SummaryAction,ui::Element*,const MauiEvent&);                // 0xcabeb0..0xcac2c0
    void Update();                                                            // 0xca68d0
    ui::Scene* Current() const { return scene; }                              // 0xca5650
    bool Visible() const;
    const std::string& Platform() const { return platform; }
    ui::Element* SelectedGroup() const { return current<groups.size()?groups[current]:nullptr; } // 0xcab580
};
} // namespace Moho
