#pragma once
#include "ResearchPanel.h"
#include "UIScene.h"

namespace Moho::ui {
// A button owns one slot in the layout. The remaining four slots are
// optional images and text. Only populated slots enter the scene and the
// two control lists, whose elements must remain stable until the next clear.
struct ResearchControls {
    using Node=ResearchPanel::Node;
    using Grid=ResearchPanel::GridData;
    static constexpr unsigned stride=5,icon=1,disabled=2,over=3,label=4;
    Scene& tree;
    std::vector<Element> &cells,&links;
    LayerList& controls;
    LayerList* lines=nullptr;
    std::function<void(Element*)> focus;
    std::function<void(Element&,const Node&)> refresh;

    ResearchControls(Scene& s,std::vector<Element>& c,std::vector<Element>& l,LayerList& list)
        : tree(s),cells(c),links(l),controls(list) {}
    void Clear();
    void Build(const ResearchPanel&,const std::vector<Node>&,bool open,bool& dirty); // 0xbfb400
    void Initial(const Grid&,const std::string& layout,
                 const std::function<void(Element&)>& rollover) const;         // 0xbfff80
    static void Style(std::vector<Element>&,std::size_t index,const Node&,const Grid&);
};
} // namespace Moho::ui
