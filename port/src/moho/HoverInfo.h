#pragma once
#include <string>
#include <vector>

namespace Moho {
class UserUnit;
class LuaObject;
}

namespace Moho::ui {
// Values are regenerated for each hovered target. The six layouts are
// numbered as in pc_hover_box. Zero means the panel should disappear.
struct HoverInfo {
    int group=0;
    unsigned rank=0;
    bool health=false,shield=false,veterancy=false,resources=false;
    float healthFill=0,shieldFill=0,rankFill=0;
    std::string title,description,icon;
    std::string healthText,shieldText,rankText,mass,energy,research,count;
    static HoverInfo Describe(const UserUnit*,bool thumbnail,bool owned,
                              const LuaObject& experience,
                              const std::vector<const UserUnit*>& cargo,
                              const std::string& iconRoot="/textures/ui/common/icons/hud/units");
};
} // namespace Moho::ui
