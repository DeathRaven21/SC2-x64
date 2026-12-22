#pragma once
#include "FrontendMenuHost.h"
#include "GSMGameData.h"

class GameSessionManager;
struct lua_State;
namespace Moho {
enum class ExclusionAction { Press,Accept,Cancel,Analog,Button };

struct SkirmishExclusionsHost : FrontendMenuHost<ExclusionAction> {
    lua_State* lua=nullptr;
    GameSessionManager* session=nullptr;
    const bool* multiplayer=nullptr;
    std::function<ui::Element*()> currentFocus;
    std::function<std::string(int)> optionHelp;
    std::function<void(const std::string&,const std::string&)> announce;
    std::function<void(const GSMGameData&,unsigned)> submitGame;
    std::function<void()> refreshOptions;
};

// Opening takes an editable snapshot. Accept merges only the exclusions
// back into a fresh session record so unrelated changes survive the popup.
class SkirmishExclusions {
public:
    explicit SkirmishExclusions(SkirmishExclusionsHost& owner) : host(owner) {} // 0xc6a190
    ~SkirmishExclusions()=default;                                             // 0xc6a210
    void Initialize();                                                         // 0xc6a250
    void Shutdown();                                                           // 0xc6a360
    void Activate(bool);                                                       // 0xc6a390
    void Populate();                                                           // 0xc6a520
    void Select(ui::Element*);                                                 // 0xc6b050
    void ToggleSelected();                                                     // 0xc6b350
    void Toggle(const char*);                                                  // 0xc6b6d0
    void Accept();                                                             // 0xc6b9c0
    bool Dispatch(ExclusionAction,const MauiEvent&,const char* argument="");

    SkirmishExclusionsHost& host;
    bool active=false;
    ui::Scene* menu=nullptr;
    ui::Element* previous=nullptr;
    ui::Element* selected=nullptr;
    int offset=0;
    GSMGameData game;
    int count=0;
    bool initialized=false;
private:
    static constexpr int pageSize=9;
    void Visible(const std::string&,bool);
    void Check(ui::Element&,bool);
    void Arrows(int,bool);
    void Row(int,const std::string&,bool);                                     // 0xc6ab80
    void Flip(const std::string&);
    void Move(const MauiEvent&);                                              // 0xc6c630
};
} // namespace Moho
