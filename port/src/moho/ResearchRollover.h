#pragma once
#include "ResearchPanel.h"
#include "ResearchHover.h"
#include "ResearchTooltip.h"

namespace Moho::ui {
// Both the PC popup and the controller sidebar read the same research table.
// The popup uses the scene's localized captions to join prerequisites.
struct ResearchRollover {
    UserOrderContext& orders;
    ResearchPanel& panel;
    ResearchTooltip& tips;
    ResearchHover& hover;
    const LuaObject& definitions;
    std::function<std::string(const char*,const char*)> caption;
    std::function<void(Element&,const std::string&)> setText;
    std::function<std::string(std::string)> translated;
    ResearchRollover(UserOrderContext& client,ResearchPanel& data,ResearchTooltip& text,
                     ResearchHover& view,const LuaObject& research)
        : orders(client),panel(data),tips(text),hover(view),definitions(research) {}
    void Show(Element& button);                                                // 0xbfea90
};
} // namespace Moho::ui
