#pragma once
#include <array>
#include <map>
#include <string>

struct lua_State;
namespace Moho {
class RAbilityBlueprint;
class UserOrderContext;
namespace ui {
class Scene;
class ScenePainter;
struct Element;

// The eight extra PC buttons are shared by command capabilities and
// blueprint abilities. Their slot preferences come from UIOrdersTable.
class HudCommandBar {
    struct Entry {
        std::string name,title,bitmap,behavior;
        int slot=-1;
    };
    struct Slot {
        Element* button=nullptr;
        Element* clock=nullptr;
        const Entry* entry=nullptr;
        const RAbilityBlueprint* ability=nullptr;
        std::string bitmap;
    };
    std::array<Slot,8> slots{};
    std::map<std::string,Entry> definitions;
    Element* attack=nullptr;
    bool cannonActive=false;
    const Entry* Find(const std::string&) const;
public:
    bool Load(lua_State*,Scene&);
    bool Update(ScenePainter&,const UserOrderContext&,int tick,float fraction);
    bool Visible() const;
    void Hover(Scene&,const Element*) const;
    void Activate(UserOrderContext&,const Element&) const;
};
} // namespace ui
} // namespace Moho
