#pragma once
#include "HudCommandTooltip.h"
#include "HudCommandSetup.h"
#include <tuple>
#include <array>
#include <functional>
#include <map>
#include <string>

struct lua_State;
namespace Moho {
class RAbilityBlueprint;
class UserOrderContext;
namespace ui {
class Scene;
class ScenePainter;
struct HudCommandScene;
struct Element;

// The eight extra PC buttons are shared by command capabilities and
// blueprint abilities. Their slot preferences come from UIOrdersTable.
class HudCommandBar {
    struct Entry {
        std::string name,bitmap,behavior;
    };
    struct Slot {
        Element* button=nullptr;
        Element* clock=nullptr;
        const Entry* entry=nullptr;
        const RAbilityBlueprint* ability=nullptr;
        bool activated=false;
        std::string preparedPath;
    };
    std::array<Slot,8> slots{};
    std::map<std::string,Entry> definitions;
    Element* attack=nullptr;
    HudCommandScene* layout=nullptr;
    HudCommandSetup setup;
    using Stamp=std::tuple<unsigned,unsigned,bool,const RAbilityBlueprint*>;
    std::vector<Stamp> current,assigned;
    HudCommandTooltip tips;
    HudCommandTooltip::Source selection,prior;
    SEconValue stored;
    Element* previous=nullptr;
    const Entry* Find(const std::string&) const;
public:
    bool Load(HudCommandScene&);
    bool Update(Scene&,ScenePainter&,const UserOrderContext&,int tick,float fraction);
    bool Visible() const;
    const Element* ClockAt(const Element&,int x,int y) const;
    void Hover(Scene&,const Element*,
               const std::function<std::string(const char*,const char*)>& text={});
    void Activate(UserOrderContext&,const Element&) const;
};
} // namespace ui
} // namespace Moho
