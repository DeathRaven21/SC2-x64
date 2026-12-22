#include "WorldCursorStats.h"
#include "CameraImpl.h"
#include "HeightMap.h"
#include "SimulationCoords.h"
#include "StatValues.h"
#include "gpg/Str.h"
#include <cmath>

namespace Moho {
namespace {
struct CursorStats {
    StatItem *position=nullptr,*elevation=nullptr,*cell=nullptr;
    StatItem *worldLod=nullptr,*worldDistance=nullptr,*miniLod=nullptr,*miniDistance=nullptr;
    std::uint64_t generation=0;
};

StatItem& Stat(EngineStats& stats,StatItem*& slot,const char* path,EStatType type) {
    if (!slot) {
        bool created=false;
        slot=stats.FindUnlocked(path,true,&created);
        if (created) slot->SetType(type);
        SetStatMode(*slot,STAT_PULSE_NONE);
    }
    return *slot;
}
} // namespace

void UpdateCursorStats(const CameraImpl& camera,const HeightMap& heights,const WorldCursor& hit) {
    auto name=gpg::STR_ToLower(camera.Name());
    bool world=name=="worldcamera";
    if (!world && name!="minimap") return;
    auto& stats=EngineStats::Get();
    std::unique_lock<gpg::TimedMutex> lock(stats.mMutex);
    static CursorStats cache;                                                  // 0x18f95fc..0x18f9614
    if (cache.generation!=stats.mRemovalGeneration) {
        cache={};
        cache.generation=stats.mRemovalGeneration;
    }
    const auto& p=hit.position;
    if (world) {
        SetStatValue(Stat(stats,cache.position,"Camera_Cursor_Position",STAT_TYPE_STRING),
                     gpg::STR_Printf("x=%.2f,y=%.2f,z=%.2f",p.x,p.y,p.z));
        SetStatValue(Stat(stats,cache.elevation,"Camera_Cursor_Elevation",STAT_TYPE_FLOAT),
                     float(heights.View().Sample(p.x,p.z)));
        auto cell=SOCellPos::FromCenter({p.x,p.z},1,1);
        SetStatValue(Stat(stats,cache.cell,"Camera_Cursor_OCell",STAT_TYPE_STRING),
                     gpg::STR_Printf("x=%i,z=%i",cell.x,cell.z));
    }
    SetStatValue(Stat(stats,world?cache.worldLod:cache.miniLod,
                      world?"Camera_Cursor_LODMetric":"Minimap_Cursor_LODMetric",STAT_TYPE_FLOAT),
                 float(camera.WorldWidth(p)));
    // Keep the two single-precision operations even for a stationary focus.
    float y=camera.Focus().y+camera.Distance();
    SetStatValue(Stat(stats,world?cache.worldDistance:cache.miniDistance,
                      world?"Camera_FocusDistance":"Minimap_FocusDistance",STAT_TYPE_FLOAT),
                 std::fabs(y-camera.Focus().y));
}
} // namespace Moho
