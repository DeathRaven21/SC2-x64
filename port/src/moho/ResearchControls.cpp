#include "ResearchControls.h"
#include "ResearchRefresh.h"
#include "ScriptColor.h"
#include "UISceneButton.h"
#include "UISceneDefaults.h"
#include "UISceneNavigation.h"
#include <algorithm>
#include <cmath>

namespace Moho::ui {
namespace {
const std::string& Value(const std::map<std::string,std::string>& values,const char* key) {
    static const std::string empty;
    auto it=values.find(key);
    return it==values.end()?empty:it->second;
}
void Anchor(Element& e,const Scene& tree) {
    e.layout.middleX={tree.width/2-e.rect.x0,1};
    e.layout.middleY={tree.height/2-e.rect.y0,1};
}
void Connect(Element& line,const gpg::Rect2i& to,const gpg::Rect2i& from,int height) {
    // Both center coordinates use half the button width. The strip is drawn
    // from the dependent node back to its prerequisite, with inverted Y edges.
    int x=to.x0+(to.x1-to.x0)/2,y=to.y0+(to.x1-to.x0)/2;
    int dx=from.x0+(from.x1-from.x0)/2-x,dy=from.y0+(from.x1-from.x0)/2-y;
    x+=dx/2;
    y+=dy/2;
    int half=int(std::sqrt(double(dx)*dx+double(dy)*dy))/2;
    line.rect={x-half,y+height/2,x+half,y-height/2};
    line.rotation=float(std::atan2(double(dy),double(dx)));
    line.order=500;
}
}

void ResearchControls::Clear() {
    for (auto* control:controls) {
        control->SetParent(nullptr);
        tree.DetachLayer(control);
    }
    for (auto& line:links) tree.DetachLayer(&line);
    controls.clear();
    if (lines) lines->clear();
    cells.clear();
    links.clear();
}

void ResearchControls::Build(const ResearchPanel& panel,const std::vector<Node>& nodes,
                             bool open,bool& dirty) {
    if (!open) return;
    dirty=false;
    if (auto* group=tree.Find("rg_unit_type")) if (focus) focus(group);
    Clear();
    auto* frame=tree.Find("grid_frame");
    if (!frame) return;
    auto* group=tree.Find("g_research_items");
    auto& grid=panel.Grid();
    cells.resize(nodes.size()*stride);
    std::size_t paths=0;
    auto add=[&](Element& control) {
        Anchor(control,tree);
        controls.push_back(&control);
        tree.AddLayer(control);
    };
    for (std::size_t i=0;i<nodes.size();++i) {
        const auto& node=nodes[i];
        int x=node.Left(grid,frame->rect.x0),y=node.Top(grid,frame->rect.y0);
        auto* row=cells.data()+i*stride;
        auto& button=row[0];
        button=NewButton(node.tech);
        button.userData=int(node.id);
        button.SetParent(group);
        button.rect={x,y,x+grid.elementWidth,y+grid.elementHeight};
        button.order=1000;
        button.AddActions(22,{{"AttemptResearch",node.tech}});
        button.AddActions(2,{{"ResearchRollover",node.tech},{"PlaySound",Value(grid.sounds,"rollover")}});
        button.AddActions(4,{{"ResearchRolloff",node.tech}});
        button.AddActions(16,{{"JoystickButtonHandler",node.tech}});
        button.AddActions(12,{{"JoystickNavHandler",node.tech}});
        add(button);

        if (!node.icon.empty() && node.icon.front()=='/') {
            auto& image=row[icon];
            image=NewImage("icon_"+node.tech);
            image.order=1001;
            image.skipHit=true;
            image.style.textures[0]=node.icon;
            int cx=x+grid.elementWidth/2,cy=y+grid.elementHeight/2;
            int w=grid.iconWidth/2,h=grid.iconHeight/2;
            image.rect={cx-w,cy-h,cx+w,cy+h};
            add(image);
        }
        for (auto slot:{disabled,over}) {
            auto& image=row[slot];
            const char* key=slot==over?"over":"disabled";
            image=NewImage(std::string(key)+"_"+node.tech);
            image.order=1000+slot;
            image.skipHit=true;
            image.visible=slot!=over;
            image.rect=button.rect;
            image.style.textures[0]=Value(grid.images,key);
            add(image);
        }
        if (panel.HasLevels(node.tech)) {
            auto& level=row[label];
            level=NewLabel("label_"+node.tech);
            level.order=1002;
            level.skipHit=true;
            level.userData=button.userData;
            level.style.font=grid.levelFont;
            level.rect={x+grid.levelX,y+grid.levelY,button.rect.x1+grid.levelX,button.rect.y1+grid.levelY};
            add(level);
        }
        if (refresh) refresh(button,node);
        else Style(cells,i,node,grid);
        paths+=node.prerequisites.size();
    }
    links.reserve(paths);
    for (std::size_t i=0;i<nodes.size();++i) {
        auto& node=nodes[i];
        for (const auto& key:node.prerequisites) {
            auto previous=std::find_if(nodes.begin(),nodes.end(),[&](const Node& n){return n.tech==key;});
            if (previous==nodes.end()) continue;
            auto& line=links.emplace_back(NewImage(ResearchRefresh::Path(node,*previous)));
            line.style.textures[0]=(node.flags&previous->flags&2)?grid.lineActive:grid.lineInactive;
            Connect(line,cells[i*stride].rect,cells[std::size_t(previous-nodes.begin())*stride].rect,
                    grid.lineHeight);
            Anchor(line,tree);
            tree.AddLayer(line);
            if (lines) lines->push_back(&line);
        }
    }
}

void ResearchControls::Initial(const Grid& grid,const std::string& layout,
                               const std::function<void(Element&)>& rollover) const {
    auto* tip=tree.Find("g_tooltip");
    auto initial=grid.initial.find(layout);
    if (tip) tip->SetVisible(initial!=grid.initial.end());
    if (initial==grid.initial.end()) return;
    auto* target=tree.Find(initial->second.c_str());
    if (!target) return;
    if (target->skipHit) {
        auto* next=Navigate(target,7,0,-1,45.f,2,true);
        if (!next || target==next) {
            if (tip) tip->SetVisible(false);
            return;
        }
        target=next;
    }
    if (focus) focus(target);
    if (rollover) rollover(*target);
}

void ResearchControls::Style(std::vector<Element>& cells,std::size_t index,
                             const Node& node,const Grid& grid) {
    using S=ResearchPanel::State;
    if (index>=cells.size()/stride) return;
    auto* row=cells.data()+index*stride;
    auto& button=row[0];
    bool blocked=node.state==S::Disabled;
    button.enabled=!blocked;
    button.skipHit=button.secondary=blocked;
    row[disabled].SetVisible(blocked);
    if (!blocked) {
        auto* normal=Value(grid.images,node.ImageKey()).c_str();
        SetButtonTextures(button,normal,Value(grid.images,node.ImageKey(true)).c_str(),normal,normal,{},{});
    }
    const char* key=node.state==S::Researched?"researched":node.state==S::Locked?"locked":
                    node.state==S::Available?"unresearched":blocked?"disabled":"unavailable";
    if (!row[icon].name.empty()) SCR_ParseColor(Value(grid.colors,key).c_str(),row[icon].style.color);
    if (!row[label].name.empty() && node.level) row[label].style.text=std::to_string(node.level);
}
} // namespace Moho::ui
