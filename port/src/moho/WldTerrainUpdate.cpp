#include "WldTerrainRes.h"
#include "WldTerrainState.h"
#include "CameraImpl.h"
#include "CameraList.h"
#include "GridLine.h"
#include "HeightMap.h"
#include "UserMeshSight.h"
#include "UserResearch.h"
#include "UserWorldSettings.h"
#include <algorithm>
#include <cmath>

namespace Moho {
namespace {
bool InView(gpg::Rect2i area,gpg::Rect2i visible) {
    // A completely contained rectangle qualifies even if one edge is empty.
    if (area.x0>=visible.x0 && area.y0>=visible.y0 &&
        area.x1<=visible.x1 && area.y1<=visible.y1) return true;
    return std::max(area.x0,visible.x0)<std::min(area.x1,visible.x1) &&
           std::max(area.y0,visible.y0)<std::min(area.y1,visible.y1);
}
}

void CWldTerrainRes::ApplyHeightChanges(const HeightMap& source,const UserMeshSight& sight,
                                         const CameraList& cameras) {
    auto* camera=cameras.Find("WorldCamera");
    auto& pending=mState->changes;
    if (!camera || camera->Distance()>UserWorldSettings::syncTerrainLOD || pending.empty() || !HasMap()) return;
    if (source.Width()!=Heights().Width() || source.Height()!=Heights().Height()) return;
    auto box=Heights().VisibleBounds(camera->View().world);
    gpg::Rect2i visible{FloorToInt(box.low.x),FloorToInt(box.low.z),
                        RoundToInt(std::ceil(box.high.x)),RoundToInt(std::ceil(box.high.z))};
    auto* army=sight.player.Army(sight.focus);
    gpg::Rect2i changed{};
    HeightMap* target=nullptr;
    for (auto it=pending.begin();it!=pending.end();) {
        auto area=*it;
        if (!InView(area,visible) || (army && !sight.VisibleHeightArea(*army,area))) {
            ++it;
            continue;
        }
        if (!target) {
            target=&Map().MutableHeights();
            changed=area;
        } else {
            changed.x0=std::min(changed.x0,area.x0);
            changed.y0=std::min(changed.y0,area.y0);
            changed.x1=std::max(changed.x1,area.x1);
            changed.y1=std::max(changed.y1,area.y1);
        }
        // Keep the source pointer within its storage even on a clipped edge.
        auto samples=area;
        samples.x0=std::max(samples.x0,0);
        samples.y0=std::max(samples.y0,0);
        if (samples.x0<source.Width() && samples.y0<source.Height()) {
            auto offset=std::size_t(samples.y0)*source.Width()+samples.x0;
            target->Copy(samples,source.Data()+offset,source.Width());
        }
        target->UpdateRanges(area);
        it=pending.erase(it);
    }
    if (target) target->UpdateErrors(changed);
}
} // namespace Moho
