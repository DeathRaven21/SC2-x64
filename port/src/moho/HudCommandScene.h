#pragma once
#include "HudCommandPanel.h"
#include "LuaObject.h"
#include "STIUnitInfo.h"
#include "ResourceId.h"
#include "HudCommandCost.h"
#include <map>
#include <vector>
#include <array>
#include <string>

namespace Moho::ui {
enum class CommandAction {
    Attack,Stop,Assist,Move,Patrol,FireMode,Extra,Button,Analog,Enter,Hide,Options,ShowTip,HideTip
};

struct HudCommandHost {
    lua_State* lua=nullptr;
    bool controller=false;
    SceneTransitions transitions;
    std::function<Scene*(const char*,const char*)> load;
    std::function<void(const char*)> remove,unbind;
    std::function<void(const char*,CommandAction)> bind;
    std::function<void(const std::string&)> prefetch;
    std::function<void()> installOrderHandler;
};

// A match owns one command panel. PC buttons and controller directions
// resolve from the same order definitions, with different scene layouts.
struct HudCommandScene {
    struct Direction {
        Element *icon=nullptr,*flash=nullptr,*status=nullptr;
        unsigned command=0x80000000u;
        std::string ability;
        unsigned index=0;
    };                                                                         // 0xbc2880, 0xbc2c30
    struct Count {
        Element *background=nullptr,*queued=nullptr,*value=nullptr;
    };
    struct Cost {
        Element *group=nullptr,*icon=nullptr,*mass=nullptr,*energy=nullptr;
    };                                                                         // 0xbc28f0
    explicit HudCommandScene(HudCommandHost& h):host(h) {}                      // 0xbc29d0
    HudCommandScene(const HudCommandScene&)=delete;
    HudCommandScene& operator=(const HudCommandScene&)=delete;
    void Initialize();                                                         // 0xbc2e50
    void Shutdown();                                                           // 0xbc3b50

    HudCommandHost& host;
    HudCommandPanel panel;
    Scene* commands=nullptr;
    LuaObject orders,keys;
    std::vector<RResId> controllerAbilities;                                    // 0x18f33ec
    std::array<std::map<std::string,float>,2> controllerGroups;                    // progress, availability
    std::array<std::string,8> buttons;
    std::vector<UnitAbilityInfo> abilities;                                    // 0x18f34f8
    std::vector<std::string> names;
    std::vector<RResId> available;
    HudCommandCost stock;
    std::array<Element*,8> labels{};
    std::array<Direction,8> directions;
    std::array<Count,2> counts{};
    std::array<Cost,4> costs{};
    unsigned common=0x80000000u;
    unsigned hovered=0;
    std::string activeAbility;
    bool cannon=false;
};
} // namespace Moho::ui
