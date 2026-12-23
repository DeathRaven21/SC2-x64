#pragma once
#include "CustomAIPlayer.h"
#include "LuaBinder.h"
#include "ScoreboardPlayer.h"
#include "UISceneBindings.h"
#include "UISceneTransitions.h"
#include <array>
#include <map>
#include <memory>

struct GSMPlayerData;
class GameSessionManager;
namespace Moho {
struct SCGameSessionServices;
struct UserArmyContext;
struct UserFrameServices;
struct WorldSelection;
struct WorldViewGestures;
struct WorldViewPanel;

namespace ui {
class SceneRuntime;
struct ScoreboardHost {
    SCGameSessionServices* session=nullptr;
    const WorldSelection* selection=nullptr;
    const UserArmyContext* armies=nullptr;
    std::function<int()> focusArmy;
    std::function<GameSessionManager*()> current;
    WorldViewGestures* gestures=nullptr;
    WorldViewPanel* panel=nullptr;
    bool controller=false;
    bool* navigation=nullptr;
    Element* defaultFocus=nullptr;
    lua_State* lua=nullptr;
    UICustomAI::ScriptReader reader;
    SceneActions* actions=nullptr;
    SceneTransitions transitions;
    ID3DDeviceResources* device=nullptr;
    SceneTextures* textures=nullptr;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,play;
    std::function<void(Element*)> focus;
    std::function<std::string(const char*,const char*)> text;
    std::function<float(const Element&,const char*)> measureText;
    std::function<void()> start,requestBet;
    std::function<void(bool)> hideWorld;
    std::function<bool(unsigned)> hasVoice,muted;
    std::function<void(unsigned,bool)> setMuted;
    std::function<void(std::function<void(unsigned)>)> speaking;
    std::function<bool(unsigned,float&,int&)> connectionStats;
    void Attach(SceneRuntime&);
};

struct ScoreboardRow {                                                        // 0xc07700
    int army=-1;
    Element *group=nullptr,*team=nullptr,*name=nullptr,*score=nullptr;
    Element *mic=nullptr,*background=nullptr,*micMuted=nullptr;
    Element *teamColor=nullptr,*faction=nullptr,*ping=nullptr,*sim=nullptr;
    ScoreboardPlayer* player=nullptr;                                         // group +0x50
};

class Scoreboard {
    ScoreboardHost& host;
    std::unique_ptr<CScrLuaBinder> updateBinding,toggleBinding;
    std::vector<ScoreboardPlayer> players;
    std::map<int,ScoreboardPlayer*> byArmy;
    std::shared_ptr<int> listener;
    bool pad=false;
    Element *ping=nullptr,*sim=nullptr,*title=nullptr,*card=nullptr;
    Element *challenge=nullptr,*challengeButton=nullptr,*challengeLabel=nullptr;
    Element *challengeBack=nullptr,*challengeFrame=nullptr,*multiplier=nullptr;

    const UserFrameServices* Frames() const;
    const UserArmyContext* Armies() const;
    GameSessionManager* Manager() const;
    GameSessionManager* Current() const;
    bool Campaign() const;
    bool Multiplayer() const;
    bool CanChallenge() const;
    int FocusArmy() const;
    void Populate();
    void Display(ScoreboardRow&,ScoreboardPlayer&,bool initial);
    void Image(Element*,const char*) const;
    void Label(Element*,const std::string&,bool truncate=false) const;
    void Buttons(Element&,const char* normal,const char* down,const char* over,const char* disabled) const;
    void Highlight(int row,bool selected);
    void Card(int lowest);
    void Mute(Element&);
    void RequestBet();
    void Listen(bool);
    void Voice(const GSMPlayerData&,bool talking);
    void UpdateConnections(float);
    void Bind();
    bool Dispatch(unsigned,Element&,const MauiEvent&);
public:
    explicit Scoreboard(ScoreboardHost& h):host(h) {}                          // 0xc07750
    ~Scoreboard();                                                            // 0xc07a50
    Scoreboard(const Scoreboard&)=delete;
    Scoreboard& operator=(const Scoreboard&)=delete;
    Scene* scene=nullptr;                                                      // 0x18f4a64
    bool active=false,multiplayer=false;
    std::array<ScoreboardRow,8> rows;
    std::vector<ScoreboardPlayer*> order;
    int selected=0;
    float elapsed=0;
    std::map<int,float> timers;                                               // 0x18f4c98

    void Register(lua_State*);
    void Register(LuaInitGroups&);
    void RegisterToggle(lua_State*);
    bool Initialize();                                                        // 0xc07b50
    void Shutdown();                                                          // 0xc08c00
    void Activate(bool);                                                      // 0xc08d10
    void Close() { Activate(false); }                                         // 0xc0a8e0
    void Update(float);                                                       // 0xc093a0
    void Speaking(unsigned);                                                  // 0xc09b60
    void Refresh();                                                           // 0xc0a0d0
    void SetScore(int army,int score);                                        // 0xc0a6d0
    void Navigate(bool up);                                                   // 0xc0a7d0
    void Toggle();                                                            // 0xc0a8f0
    void ToggleFromScript();                                                  // 0xc0ae10
    ScoreboardPlayer* Player(int army) const;
};
} // namespace ui
} // namespace Moho
