#pragma once
#include <array>
#include <functional>
#include <string>
#include <vector>

namespace Moho {
class UserUnit;
class RAbilityBlueprint;
struct SEconValue;
namespace ui {
struct HudCommandScene;
struct Element;

// The PC command buttons use 0 for empty, 1 for an ordinary command and
// a borrowed ability pointer otherwise. Keep the pointers out of userData.
struct HudAbilitySlots {
    using Units=std::vector<const UserUnit*>;
    struct Frame {
        int tick;
        float fraction;
        const SEconValue* stored;
        bool noRush,escaped;
    };
    std::array<const RAbilityBlueprint*,8> owners{};
    static int Preferred(const HudCommandScene&,const std::string&);
    void Update(HudCommandScene&,const Units&,const Frame&,bool keepIcons,
                const std::function<void(Element&)>& refresh={});              // 0xbc6d80
};
} // namespace ui
} // namespace Moho
