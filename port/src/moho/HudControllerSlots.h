#pragma once
#include "HudCommandScene.h"
#include <array>
#include <functional>
#include <string>
#include <vector>

namespace Moho::ui {
// Controller commands share two banks of four directions. The original
// fills commands with preferred positions before automatic assignments.
struct HudControllerSlots {
    struct Frame {
        RRuleGameRules* rules=nullptr;
        const SSTIArmyVariableData* army=nullptr;
        int tick=0;
        float fraction=0;
        std::function<bool(const UserUnit&,const char*)> category;
        std::array<bool,8> held{};  // D-pad up, left, right, down, Y, X, B, A
    };
    using Units=std::vector<UserUnit*>;
    HudCommandScene& layout;
    unsigned costCount=0;
    std::function<void(const char*)> prepare;
    std::function<void(Element&)> refresh;
    std::function<void(Element&,const char*)> texture;
    void Update(const Units&,const Frame&,bool keepIcons);                       // 0xbc8ba0
    void Assign(const Units&,const Frame&,const std::string& name,
                bool ability,bool fixed);                                       // 0xbca700
};
} // namespace Moho::ui
