#include "ResearchRefresh.h"
#include "UISceneButton.h"
#include "ScriptColor.h"
#include <algorithm>

namespace Moho::ui {
void ResearchRefresh::Lines() const {
    if (!lookup) return;
    for (const auto& node:nodes) {
        auto* control=lookup(node.tech);
        if (!control || control->kind!=Kind::Button) continue;
        for (const auto& name:node.prerequisites) {
            if (!lookup(name)) continue;
            auto it=std::find_if(nodes.begin(),nodes.end(),[&](const Node& n){return n.tech==name;});
            if (it==nodes.end()) continue;
            if (auto* line=lookup(Path(node,*it))) {
                // A level count or a queued purchase alone does not light a wire.
                line->style.textures[0]=(node.flags&it->flags&2)?grid.lineActive:grid.lineInactive;
                if (image) image(*line);
            }
            if (refresh) refresh(*control);
        }
    }
}

void ResearchRefresh::Prices(bool open) const {
    if (!open || !lookup) return;
    auto texture=[&](const char* name) {
        auto it=grid.images.find(name);
        return it==grid.images.end()?"":it->second.c_str();
    };
    for (const auto& node:nodes) {
        bool available=node.state==ResearchPanel::State::Available;
        if (!available && node.state!=ResearchPanel::State::Unavailable) continue;
        auto* control=lookup(node.tech);
        if (!control || control->kind!=Kind::Button) continue;
        auto* icon=lookup("icon_"+node.tech);
        if (!icon) continue;
        const char* up=texture(node.ImageKey());
        SetButtonTextures(*control,up,texture(node.ImageKey(true)),up,up,{},button);
        auto color=grid.colors.find(available?"unresearched":"unavailable");
        if (color!=grid.colors.end()) SCR_ParseColor(color->second.c_str(),icon->style.color);
    }
}
} // namespace Moho::ui
