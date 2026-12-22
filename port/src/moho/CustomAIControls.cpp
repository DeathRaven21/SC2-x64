#include "CustomAIMenu.h"
#include "Localization.h"
#include <algorithm>

namespace Moho::UICustomAI {
ui::Element* ControlSet::Make(ui::Kind kind,const std::string& name) {
    auto item=std::make_unique<ui::Element>();
    item->kind=kind;
    item->name=name;
    nodes.push_back(std::move(item));
    return nodes.back().get();
}
void ControlSet::Attach(ui::Scene& owner,ui::Element* detached) {
    scene=&owner;
    for (auto& item:nodes) if (item.get()!=detached) owner.AddLayer(*item);
}
ControlSet::~ControlSet() {
    // Detach first, because the first layer can be a parent of later ones.
    for (auto& item:nodes) if (item->parent) item->SetParent(nullptr);
    if (scene) for (auto& item:nodes) scene->RemoveLayer(item);
}

CategoryControls* Menu::AddHeading(const std::string& text,ui::Element* parent,int left,int top) {
    auto entry=std::make_unique<CategoryControls>();
    entry->x=left;
    entry->y=top;
    auto* label=entry->label=entry->layers.Make(ui::Kind::Label,std::string("cat_name_")+text.c_str());
    label->SetParent(parent);
    label->rect={left,top,int(unsigned(left)+unsigned(width)),int(unsigned(top)+44)};
    label->style.font="pc_title_font_3";
    label->style.text=LOC(host.lua,text.c_str());
    label->style.color=0xffffffff;
    label->skipHit=true;
    label->order=900;
    if (scene) entry->layers.Attach(*scene);
    headings.push_back(std::move(entry));
    return headings.back().get();
}

void Menu::RemoveHeading(CategoryControls* entry) {
    auto pos=std::find_if(headings.begin(),headings.end(),
                          [entry](const auto& item) { return item.get()==entry; });
    if (pos!=headings.end()) headings.erase(pos);
}

void Menu::RemoveControls(OptionList items) {
    for (auto* base:items) {
        OptionControls** controls;
        switch (int(base->type)) {
        case ECAIT_Range:controls=&static_cast<AIOption<OptionRanges>*>(base)->controls;break;
        case ECAIT_Selection:controls=&static_cast<AIOption<OptionSelection>*>(base)->controls;break;
        case 2:controls=&static_cast<AIOption<float>*>(base)->controls;break;
        case ECAIT_String:controls=&static_cast<AIOption<std::string>*>(base)->controls;break;
        default:continue;
        }
        auto position=std::find_if(rows.begin(),rows.end(),
                                  [&](const auto& row) { return row.get()==*controls; });
        if (position!=rows.end()) rows.erase(position);
        *controls=nullptr;
    }
}
} // namespace Moho::UICustomAI