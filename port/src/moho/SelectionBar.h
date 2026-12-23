#pragma once
#include "UserUnit.h"
#include <array>
#include <vector>

namespace Moho::ui {
class Scene;
class ScenePainter;
struct Element;

// Blueprint groups keep weak members. Refresh after a player frame
// before inspecting actions or dispatching another click.
class SelectionBar {
public:
    struct Group {
        RUnitBlueprint* blueprint;
        UserSelection units;
    };
    enum class Kind { None,SelUnitButton,SelScrollLeft,SelScrollRight };
    struct Action {
        Kind kind=Kind::None;
        unsigned index=0,count=0;   // one-based button index on the current page
        RUnitBlueprint* blueprint=nullptr;
        UserUnit* unit=nullptr;
        const Element* control=nullptr;
    };
    bool Update(Scene&,ScenePainter&,UserOrderContext&);
    Action Hit(int x,int y) const;
    bool Activate(UserOrderContext&,const Action&,bool rightClick=false);
    void Hover(const Action&);
    UserUnit* Tooltip() const { return dynamic_cast<UserUnit*>(hover.Get()); }
    const auto& Slots() const { return slots; }
    unsigned GroupCount() const { return unsigned(groups.size()); }               // 0xbe5150
    unsigned Offset() const { return offset; }
    bool CanScrollLeft() const { return offset!=0; }
    bool CanScrollRight() const { return offset+slots.size()<groups.size(); }

    // Data-only counterpart used before submitting commands or painting.
    bool Refresh(UserOrderContext&);
    bool Scroll(int delta);
    UserSelection Members(const Action&,bool exclude) const;
    static const char* Background(const RUnitBlueprint&);
private:
    friend class HudSelection;
    bool Rebuild(const UserSelection&,bool show);
    bool Paint(Scene&,ScenePainter*);
    std::vector<Group> groups;
    unsigned offset=0;
    std::array<Action,10> slots{};
    std::array<Action,2> arrows{};
    ScopedWeakPtr<UserEntity> hover;
    void Fill();
};
} // namespace Moho::ui
