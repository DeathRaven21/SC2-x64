#include "ResearchHover.h"

namespace Moho::ui {
Element* ResearchHover::Overlay(const Element& e) const {
    auto name="over_"+e.name;
    if (tree) if (auto* over=tree->Find(name.c_str())) return over;
    for (auto* item:controls) if (item->name==name) return item;
    return nullptr;
}

void ResearchHover::Select(Element& e) {
    if (controller) {
        if (focus) focus(&e);
        return;
    }
    current=nullptr;
    if (auto* over=Overlay(e)) {
        over->SetVisible(true);
        current=&e;
    }
}

void ResearchHover::Clear(const Element* next) {
    if (current && current!=next)
        if (auto* over=Overlay(*current)) over->SetVisible(false);
    current=nullptr;
}

void ResearchHover::Hide() {
    for (auto* e:controls)
        if (e->name.compare(0,5,"over_")==0) e->SetVisible(false);
    if (!controller && tip) transitions.SetVisible(*tip,false);
}

void ResearchHover::Enter(Element& button) {
    Clear(&button);
    if (auto* over=Overlay(button)) over->SetVisible(true);
    if (!controller && tip) transitions.SetVisible(*tip,true);
}
} // namespace Moho::ui
