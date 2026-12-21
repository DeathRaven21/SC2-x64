#pragma once
#include <string>
struct lua_State;

namespace Moho {
// UI-side buff lookup for localized INFO text on a PC research tooltip.
// The user VM owns the registered Affects tables and must outlive this view.
class ResearchTooltip {
public:
    explicit ResearchTooltip(lua_State*);
    void Load();
    std::string Expand(const std::string& localized) const;                    // 0xc016d0
private:
    lua_State* mState;
};
} // namespace Moho
