#pragma once
#include "UIListBox.h"
#include "UISceneTicks.h"

namespace Moho::ui {
// SceneTicks owns the generic controls. The live list and its scroll
// position belong to the menu, both on the title screen and in a match.
template<class Lookup>
bool DispatchListInput(SceneTicks& ticks,Element& target,const MauiEvent& event,Lookup lookup) {
    auto* owner=ListBox::InputTarget(&target);
    if (auto* list=lookup(*owner)) {
        if (list->Handle(event,ticks.actions)) return true;
        auto* parent=static_cast<Element*>(owner->parent);
        return parent && ticks.Dispatch(*parent,event);
    }
    if (ticks.Dispatch(target,event)) return true;
    // Motion that falls through a child arrow or track still highlights
    // the row next to it. A press belongs to the child alone.
    if (event.type==MET_MouseMotion || event.type==MET_MouseExit) {
        for (auto* p=owner->parent;p;p=p->parent)
            if (auto* list=lookup(*static_cast<Element*>(p)))
                return list->Handle(event,ticks.actions);
    }
    return false;
}
} // namespace Moho::ui
