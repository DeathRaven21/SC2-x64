#include "CameraImpl.h"
#include "CameraList.h"
#include "HeightMap.h"
#include "WldTerrainRes.h"
#include "UserWorldSettings.h"
#include "model_sight_native.h"
#include "worldheights_fixture.h"

namespace worldheights {
using namespace Moho;
struct Native : modelsight::Native {
    HeightMap source{side,side},initial{side,side};
    STIMap local{initial};
    CWldTerrainRes terrain{local};
    CameraImpl camera{side,side};
    CameraList cameras;
    explicit Native(const modelsight::Sample& sample):modelsight::Native(sample) {
        initial.UpdateRanges({0,0,side,side});
        initial.UpdateErrors({0,0,side,side});
        cameras.Add(camera);
    }
    bool Visible(U which,Rect area) {
        return sight.VisibleHeightArea(armies[which],area);
    }
    void Queue(Rect r) { terrain.QueueHeightChange(r); }
    void Limit(float distance) { UserWorldSettings::syncTerrainLOD=distance; }
    void Apply(bool active,float distance,gpg::Plane* planes,U count,bool observer) {
        auto& f=camera.View().world;
        f.Reset();
        if (count) f.planes.InsertRange(f.planes.begin(),planes,planes+count);
        f.Rebuild();
        camera.distance=distance;
        CameraList empty;
        if (observer) sight.focus=~0u;
        terrain.ApplyHeightChanges(source,sight,active?cameras:empty);
    }
    void Trace() const {
        worldheights::Trace(local.Heights());
        auto& pending=terrain.PendingHeights();
        Print(U(pending.size()));
        for (auto& r:pending) Print(r);
    }
};
} // namespace worldheights

int main(int argc,char** argv) { return worldheights::Run<worldheights::Native>(argc,argv); }
