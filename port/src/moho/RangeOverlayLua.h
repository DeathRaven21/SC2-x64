#pragma once
#include "LuaBinder.h"
#include <string>
#include <vector>

namespace Moho {
class RangeRenderer;

// The UI keeps the requested names even when a filter is not defined.
// Each viewport resolves them against the filter table at draw time.
struct RangeOverlaySession {
    std::vector<std::string> names;                                            // +0x534
    RangeRenderer* renderer=nullptr;
    bool economy=false,teamColors=false;                                       // +0x544,+0x545
    const auto& OverlayNames() const { return names; }                         // 0x9fded0
};

class RangeOverlayLuaBindings {
public:
    RangeOverlayLuaBindings(LuaInitGroups&,RangeOverlaySession*);
private:
    CScrLuaBinder define,select;
};
void RegisterRangeOverlayBindings(lua_State*,RangeOverlaySession*);
} // namespace Moho
