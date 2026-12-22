#include "ResearchDisplay.h"
#include "UserResearch.h"
#include <cmath>
#include <cstdio>

namespace Moho::ui {
void ResearchDisplay::OnEvent(UserResearchChange change) {
    if (focus && focus()==&change.army) Changed(change.id);
}

void ResearchDisplay::Changed(unsigned id) {
    Element* button=nullptr;
    if (controls) for (auto* item:*controls) {
        if (unsigned(item->userData)==id && item->kind==Kind::Button) {
            button=item;
            break;
        }
    }
    if (refresh) refresh(button);
    Points();
    pending=true;
}

void ResearchDisplay::Points() {
    auto* army=focus?focus():nullptr;
    if (!army || !tree) return;
    auto* label=tree->Find("label_research_points");
    if (!label) return;
    // Display the published total, independently of predicted purchase costs.
    float value=std::floor(army->mVariable.mEconomy.mValues[0].mResearch);
    char text[64];
    std::snprintf(text,sizeof text,"%0.0f",double(value>99.f?99.f:value));
    label->style.text=text;
}
} // namespace Moho::ui
