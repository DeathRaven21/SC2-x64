#pragma once
#include "ArmyScore.h"
#include "FrontendMenuHost.h"
#include "SteamMatchStats.h"
#include "UISceneRadio.h"
#include <array>
#include <memory>

struct GSMGameData;
namespace Moho {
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
};

// The three detail tables own their keys and values. Only the source
// counters point into the summary's own snapshot of the completed game.
struct SummaryPlayer {                                                        // 0xca5120
    SummaryPlayer()=default;
    SummaryPlayer(const SummaryPlayer&);                                       // 0xca7420
    SummaryPlayer& operator=(const SummaryPlayer&)=default;
    bool operator()(const SummaryPlayer*,const SummaryPlayer*) const;           // 0xca5630
    void Sort(std::vector<SummaryPlayer*>&) const;                             // 0xcb0980

    unsigned slot=0;
    std::string name;
    bool field20=false;
    unsigned color=0;
    std::string faction,flag;
    int army=-1;
    float score=-1;
    int team=1;
    ArmyScore* counters=nullptr;
    std::array<ArmyScore,3> detail;
};

class MultiplayerSummary {
    MultiplayerSummaryHost& host;
    ui::Scene* scene=nullptr;
    bool visible=false;
    std::string platform="pc";
    std::array<ui::Element*,4> tabs{},selected{},groups{};
    ui::Element* prompt=nullptr;
    std::array<ui::Element*,8> ranks{};

    void SetText(ui::Element*,const std::string&);
    void Rating();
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
    bool localWon=false;
    int category=0,statCount=0,stat=0;
    std::map<unsigned,bool> profiles;

    void Initialize();                                                        // 0xca5b70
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
