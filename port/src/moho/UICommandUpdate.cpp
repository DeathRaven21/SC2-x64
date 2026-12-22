#include "UICommandGraph.h"
#include "CommandGhost.h"
#include "D3DFont.h"

namespace Moho {
void UICommandGraph::Initialize(const CommandTextures& textures,unsigned tick,unsigned hoveredId,
                                CommandGhostResources* resources) {
    mFont=CD3DFont::Get(10,"Andale Mono");
    LoadStyles(textures);
    ReadWaypointParams();
    Update(tick,hoveredId,resources);
    Show(true);
}

void UICommandGraph::Update(unsigned tick,unsigned hoveredId,CommandGhostResources* resources) {
    const bool rebuild=mDirty;
    if (rebuild) {
        // A callback can request another rebuild while we collect the queues.
        mDirty=false;
        Collect(hoveredId);
        Layout();
    }
    for (auto& [key,node]:mWaypoints) {
        // The command ID remains stable when a prediction is superseded.
        // Expired links stay expired even if the ID has since been reused.
        if (node.command.Get()) node.command.Set(mOrders.commands.Find(node.id));
        if (auto* cmd=node.command.Get();cmd && !node.dragging) {
            node.position=cmd->Target(mOrders.entities).Position();
            node.weight=1;
        }
    }
    if (!rebuild) return;
    for (auto& [key,node]:mWaypoints) node.Estimate(mOrders,tick);
    if (resources && mOrders.rules)
        for (auto& [key,node]:mWaypoints)
            CreateCommandGhost(node,*mOrders.rules,*resources,tick);
}
} // namespace Moho
