#include "../src/moho/CameraImpl.h"
#include "../src/moho/HeightMap.h"
#include "../src/moho/StatValues.h"
#include "../src/moho/WorldCursorStats.h"
#include "cursorstats_fixture.h"

namespace cursorstats {
using namespace Moho;
struct Native {
    HeightMap heights{side,side};
    CameraImpl camera{side,side};
    EngineStats& stats=EngineStats::Get();
    Native() { Init(heights.Data()); }
    void Step(const Sample& s) {
        camera.tracking.name=s.name;
        camera.FocusPosition({16,s.focus,16},0);
        if (camera.Focus().y!=s.focus) std::abort();
        camera.distance=s.distance;
        std::memcpy(&camera.View().scaled,s.metric,sizeof s.metric);
        WorldCursor hit;
        hit.valid=s.valid;
        hit.position={s.position[0],s.position[1],s.position[2]};
        UpdateCursorStats(camera,heights,hit);
    }
    StatItem* Root() { return stats.Root(); }
    void Pulse() {
        SetStatMode(*stats.GetItem("Camera_Cursor_Position"),STAT_PULSE_TICK);
        SetStatMode(*stats.GetItem("Minimap_FocusDistance"),STAT_PULSE_TICK);
    }
};
} // namespace cursorstats

int main(int argc,char** argv) {
    cursorstats::Run<cursorstats::Native>(argc,argv);
    auto& stats=Moho::EngineStats::Get();
    stats.Remove("Camera");
    stats.Remove("Minimap");
    cursorstats::Native{}.Step(cursorstats::Sample(1));
    if (!stats.GetItem("Camera_Cursor_Position",false)) return 3;
}
