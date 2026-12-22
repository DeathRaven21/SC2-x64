#include "CampaignMenu.h"
#include "LuaTable.h"
#include "LuaUtility.h"
extern "C" {
#include <lua.h>
}

namespace Moho {
namespace {
using Action=CampaignAction;
struct Binding { const char* name; Action action; };
constexpr Binding callbacks[]{
    {"CampaignJoystickButtonHandler",Action::JoystickButton},
    {"CampaignJoystickAnalogHandler",Action::JoystickAnalog},
    {"SelectCampaignJoystickButtonHandler",Action::SelectButton},
    {"SelectFaction",Action::SelectFaction},
    {"CampaignUpdateToolTip",Action::Tooltip},
    {"CampaignToMainMenu",Action::ToMainMenu},
    {"StartSelectedCampaignOp",Action::Start},
    {"ButtonSelectNextOp",Action::Next},
    {"ButtonSelectPreviousOp",Action::Previous},
    {"ProgressSelectOp",Action::Progress},
    {"CampaignToggleDifficulty",Action::Difficulty},
    {"LoadCampaign",Action::Load},
    {"SkipNisToggle",Action::SkipNIS}
};
} // namespace

std::string CampaignMenu::Text(const LuaObject& obj) {
    if (!obj.Push()) return {};
    const char* text=lua_tostring(obj.State(),-1);
    std::string result=text?text:"";
    lua_pop(obj.State(),1);
    return result;
}

void CampaignMenu::Initialize() {
    index=0;
    menu=host.load("campaign_menu","frontend_campaign");
    if (menu) host.transitions.SetVisible(*menu,false);
    if (host.controller) {
        selection=host.load("select_campaign_menu","frontend_select_campaign");
        if (selection) {
            host.transitions.SetVisible(*selection,false);
            auto* wheel=selection->Find("rs_menu_wheel");
            if (wheel && host.configureWheel) host.configureWheel(*wheel,12);
        }
    }
    for (const auto& entry:callbacks) host.bind(entry.name,entry.action);
    info=LuaImportedField(host.lua,"/lua/ui/campaign/campaign_info.lua","CampaignInfo");
    auto value=LuaRawField(info,"ops_per_faction");
    if (value.Push()) {
        operationsPerFaction=LuaArgument(host.lua,-1).ToInteger();
        lua_pop(host.lua,1);
    } else operationsPerFaction=0;
    sounds.clear();
    auto table=LuaRawField(info,"sounds");
    if (LuaIsTable(table)) {
        for (LuaTableIterator it(table);it;++it)
            sounds.emplace(Text(it.Key()),Text(it.Value()));
    }
    initialized=true;
}

void CampaignMenu::Shutdown() {
    // The two joystick handlers are removed in a different order to startup.
    for (int i:{0,2,1,3,4,5,6,7,8,9,10,11,12}) host.unbind(callbacks[i].name);
    host.remove("campaign_menu");
    host.remove("select_campaign_menu");
    menu=selection=nullptr;
    preload.reset();
    initialized=false;
}
} // namespace Moho
