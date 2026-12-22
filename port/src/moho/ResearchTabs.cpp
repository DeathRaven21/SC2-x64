#include "ResearchTabs.h"
#include <cstring>

namespace Moho::ui {
namespace {
unsigned Fold(unsigned c) { return (c>='A' && c<='Z')?c+32:c; }
bool Suffix(const char* name,const char* suffix) {
    auto n=std::strlen(name),m=std::strlen(suffix);
    if (n<=m) return false;
    name+=n-m;
    for (;*suffix;++suffix,++name)
        if (Fold(*name)!=Fold(*suffix)) return false;
    return true;
}
} // namespace

std::string ResearchTabs::Layout(const std::string* forced) const {
    return forced?*forced:faction+"_"+category;
}

void ResearchTabs::Select(const std::string& tab) {
    auto* group=tree?tree->Find("rg_unit_type"):nullptr;
    if (!group) return;
    // The selected button can dispatch back into this menu.
    auto children=group->children;
    for (auto* child:children) {
        auto& button=*static_cast<Element*>(child);
        if (!Suffix(button.name.c_str(),tab.c_str())) continue;
        Background(tab);
        radio.Changed(*group,button);
        radio.Select(button,true);
        break;
    }
}

void ResearchTabs::Background(const std::string& tab) const {
    if (!background || controller) return;
    background->style.textures[0]="/textures/ui/common/researchtree/pc/bg_"+tab+".dds";
    if (refreshImage) refreshImage(*background);
}

void ResearchTabs::Change(const std::string& tab) {
    if (category==tab) return;
    category=tab;
    if (rebuild) rebuild();
    if (tree) if (auto* label=tree->Find("label_unit_type")) label->style.text=tab;
}

bool ResearchTabs::SetResearchUnitType(const std::string& tab) {
    Change(tab);
    if (rebuild) rebuild();
    Background(tab);
    if (controller && refreshTooltip) refreshTooltip();
    return true;
}
} // namespace Moho::ui
