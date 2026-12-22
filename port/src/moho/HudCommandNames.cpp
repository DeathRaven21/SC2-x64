#include "HudCommandNames.h"

namespace Moho::ui {
namespace {
constexpr struct Command {
    ERuleBPUnitCommandCaps cap;
    const char* name;
} commands[]={
    {RULEUCC_Invalid,"RULEUCC_Invalid"},
    {RULEUCC_Move,"RULEUCC_Move"},
    {RULEUCC_Attack,"RULEUCC_Attack"},
    {RULEUCC_Patrol,"RULEUCC_Patrol"},
    {RULEUCC_Stop,"RULEUCC_Stop"},
    {RULEUCC_Guard,"RULEUCC_Guard"},
    {RULEUCC_RetaliateToggle,"RULEUCC_RetaliateToggle"},
    {RULEUCC_SiloBuildAntiNuke,"RULEUCC_SiloBuildAntiNuke"},
    {RULEUCC_SiloBuildRedirectNuke,"RULEUCC_SiloBuildRedirectNuke"},
    {RULEUCC_SiloBuildNuke,"RULEUCC_SiloBuildNuke"},
    {RULEUCC_SiloBuildEMP,"RULEUCC_SiloBuildEMP"},
    {RULEUCC_Script,"RULEUCC_Script"},
    {RULEUCC_Transport,"RULEUCC_Transport"},
    {RULEUCC_Nuke,"RULEUCC_Nuke"},
    {RULEUCC_EMP,"RULEUCC_EMP"},
    {RULEUCC_Teleport,"RULEUCC_Teleport"},
    {RULEUCC_Ferry,"RULEUCC_Ferry"},
    {RULEUCC_Sacrifice,"RULEUCC_Sacrifice"},
    {RULEUCC_Dive,"RULEUCC_Dive"},
    {RULEUCC_Reclaim,"RULEUCC_Reclaim"},
    {RULEUCC_Capture,"RULEUCC_Capture"},
    {RULEUCC_Repair,"RULEUCC_Repair"},
    {RULEUCC_Jump,"RULEUCC_Jump"},
    {RULEUCC_Ability,"RULEUCC_Ability"},
    {RULEUCC_KillSelf,"RULEUCC_KillSelf"}
};
} // namespace

std::vector<std::string> HudCommandNames(unsigned caps) {
    std::vector<std::string> result;
    for (auto& item:commands) if (caps&unsigned(item.cap)) result.emplace_back(item.name);
    return result;
}

ERuleBPUnitCommandCaps HudCommandCap(const std::string& name) {
    // Dock can be supplied by a script but is never enumerated on the panel.
    if (name=="RULEUCC_Dock") return RULEUCC_Dock;
    for (auto& item:commands) if (name==item.name) return item.cap;
    return RULEUCC_Invalid;
}
} // namespace Moho::ui
