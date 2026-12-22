#pragma once
#include "ResearchPanel.h"
#include "UIScene.h"

namespace Moho::ui {
// Research paths belong to the dependent button, with one named image per
// visible prerequisite. Button slots follow the layout order of the panel.
struct ResearchRefresh {
    using Node=ResearchPanel::Node;
    const std::vector<Node>& nodes;
    const ResearchPanel::GridData& grid;
    std::function<Element*(const std::string&)> lookup;
    std::function<void(Element&)> image,button,refresh;

    ResearchRefresh(const std::vector<Node>& entries,const ResearchPanel::GridData& style)
        : nodes(entries),grid(style) {}
    static std::string Path(const Node& node,const Node& previous) {
        return "prereq_"+node.tech+"_"+previous.tech;
    }
    void Lines() const;                                                       // 0xbfd9c0
    void Prices(bool open) const;                                             // 0xbfde40
};
} // namespace Moho::ui
