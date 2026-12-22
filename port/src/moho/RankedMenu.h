#pragma once
#include "FrontendMenuHost.h"
#include "FrontendSessionArgs.h"
#include "UISceneRadio.h"

class GameSessionManager;
struct GSMGameData;
namespace Moho {
class CUserPrefs;
class SharedRandom;
class SkirmishSetup;
enum class RankedAction {
    Request,Cancel,CancelMatch,UEF,Cybran,Illuminate,Random,Assassination,Supremacy,
    Ranked,Unranked,Challenge,Increase,Decrease
};

struct RankedRequest {
    int mode=0,faction=0;
    bool challenge=false;
};
struct RankedRatings {
    unsigned short low=0,high=0,player=0;
};

struct RankedMenuHost : FrontendMenuHost<RankedAction> {
    ui::SceneRadio radio;
    CUserPrefs* preferences=nullptr;
    bool catalogReady=false;
    const bool* dlcEnabled=nullptr;
    const SkirmishSetup* catalog=nullptr;
    SharedRandom* random=nullptr;
    std::function<void()> activateMods;
    std::function<void(bool,bool)> loadSetup;
    std::function<unsigned()> ticks;
    std::function<void(int)> setMode;
    std::function<bool(const GSMGameData&,const RankedRequest&)> findGame;
    std::function<void()> cancelMatch;
    std::function<void(bool)> adjustRange;
    std::function<std::string()> displayName;
    std::function<bool()> hasAvatar;
    std::function<void(ui::Element&)> applyAvatar;
    GameSessionManager** session=nullptr;
    bool* transitioning=nullptr;                                               // 0x18f60b0
    std::function<void(GameSessionManager*,std::function<void()>)> watchMatch;
    std::function<void()> watchReady;
};

class RankedMenu {
public:
    explicit RankedMenu(RankedMenuHost& h) : host(h) {}                        // 0xc5c3b0
    ~RankedMenu()=default;                                                     // 0xc5c410
    void Initialize();                                                         // 0xc5c450
    void Activate(bool);                                                       // 0xc5c770
    void Update() {}                                                           // 0xc5c960
    void Shutdown();                                                           // 0xc5c970
    bool Dispatch(RankedAction,ui::Element&,const MauiEvent&);
    bool HasSelection() const { return faction!=0 && mode!=0; }                // 0xc5d2b0
    void Reset();                                                              // 0xc5d2d0
    bool BuildRequest(GSMGameData&,RankedRequest&);                            // 0xc5d460
    bool Status(GameSessionManager*,int state,const RankedRatings&);            // 0xc5d720
    void Matched();                                                            // 0xc5df10

    ui::Scene* menu=nullptr;
    bool pending=false,active=false,initialized=false;
    FrontendSessionArgs settings;
    int tab=0,mode=0,faction=0;
    bool challenge=false;
private:
    RankedMenuHost& host;
    ui::Element *find=nullptr,*cancel=nullptr,*cancelFind=nullptr,*search=nullptr,*options=nullptr;
    ui::Element *message=nullptr,*modes=nullptr,*factions=nullptr,*tabs=nullptr,*ranked=nullptr;
    ui::Element *assassination=nullptr,*supremacy=nullptr,*rankedText=nullptr,*unrankedText=nullptr;
    ui::Element *challengeGroup=nullptr,*challengeButton=nullptr,*mark=nullptr,*range=nullptr;
    ui::Element *player=nullptr,*avatar=nullptr,*rating=nullptr,*low=nullptr,*high=nullptr;

    bool Request();                                                            // 0xc5ca30
    void Enable(ui::Element*,bool);
    void EnableGroups(bool);
    std::string Text(const char*) const;
};
} // namespace Moho
