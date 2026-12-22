#pragma once
#include "FrontendMenuHost.h"
#include <array>
#include "LeaderboardResults.h"
#include "LeaderboardUpdater.h"

namespace Moho {
class LiveMenu;
namespace ui { struct SceneRadio; }
enum class LeaderboardAction { Analog,Button };

struct LeaderboardMenuHost : FrontendMenuHost<LeaderboardAction> {
    ui::SceneRadio* radio=nullptr;
    LiveMenu* live=nullptr;
    LeaderboardUpdater::Services worker;
    std::function<void(const char*)> selectSound;
};

struct LeaderboardRow {
    ui::Element *group=nullptr,*rank=nullptr,*player=nullptr,*games=nullptr;
    ui::Element *wins=nullptr,*score=nullptr,*skill=nullptr,*high=nullptr;
    ui::Element *average=nullptr,*background=nullptr;
};

class LeaderboardMenu {
    LeaderboardMenuHost& host;
    void SwitchCategory();
    void Analog(const MauiEvent&);
    void Button(const MauiEvent&);
public:
    explicit LeaderboardMenu(LeaderboardMenuHost&);                             // 0xc55f10
    void Initialize();                                                         // 0xc56100
    void Shutdown();                                                           // 0xc57280
    void Close();                                                              // 0xc572c0
    void UpdateTitle();                                                        // 0xc57320
    void Refresh();                                                            // 0xc574e0
    void Select(int category,bool refresh);                                     // 0xc57530
    void SetOption(int category,int option,bool refresh);                       // 0xc576a0,0xc576d0,0xc57700
    void Step(int direction);                                                  // 0xc57730,0xc577e0
    void Up();                                                                 // 0xc57860
    void Down();                                                               // 0xc57880
    void ToggleFilter();                                                       // 0xc578c0
    bool Dispatch(LeaderboardAction,const MauiEvent&);                          // 0xc57930,0xc57a60
    void Update();                                                             // 0xc57c50

    ui::Scene* scene=nullptr;
    int first=0,selected=-1,page=1,mUnknown10=1,total=-1;
    bool active=false;
    int category=0;
    std::array<int,3> options{};
    int filter=0,mUnknown30=0;
    std::array<std::array<LeaderboardRow,12>,3> rows{};
    LeaderboardResults results;
    bool leftHeld=false,rightHeld=false,initialized=false,busy=false,pending=false;
    LeaderboardUpdater updater;
};
} // namespace Moho