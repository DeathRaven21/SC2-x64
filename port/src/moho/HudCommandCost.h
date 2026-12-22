#pragma once
#include "Economy.h"
#include <functional>
#include <string>

namespace Moho {
class RUnitBlueprint;
class RAbilityBlueprint;
}
namespace Moho::ui {
class Scene;

// The PC tooltip shows one ammunition label at a time. The offensive
// launchers share one pool, the two defensive launchers share the other.
struct HudCommandCost {
    struct Stock { int current=0,capacity=0; };
    Stock offensive,defensive;
    bool nuke=false,antiNuke=false,emp=false,redirect=false;
    static bool Affordable(const std::string& command,const RAbilityBlueprint* ability,
                           const RUnitBlueprint* first,unsigned count,const SEconValue* stored); // 0xbc5810
    // Unknown commands and unused resource outputs leave the caller's values alone.
    static bool Quote(const std::string& command,const RAbilityBlueprint* ability,
                      const RUnitBlueprint* first,unsigned count,float& mass,float& energy); // 0xbca340
    void Update(Scene*,bool controller,const SEconValue* stored,
                const std::function<unsigned(const char*)>& color) const;        // 0xbc3ed0
};
} // namespace Moho::ui
