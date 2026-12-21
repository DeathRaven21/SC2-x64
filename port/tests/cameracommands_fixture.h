#pragma once
#include "float_fixture.h"
#include "worldsnapshot_fixture.h"

namespace worldselect {
constexpr const char* names[]={"WorldCamera","miniMAP","Tactical","WorldCamera"};
inline void Message(const char* text) { std::printf("<%s>",text); }

template<class Driver,class Rules> void CameraCommands(Rules rules,U n) {
    Data grids;
    for (U i=0;i<n;++i) {
        Show(i);
        SnapshotPlan p(i);
        grids.Apply(i);
        Driver d(grids,rules);
        d.Apply(p);
        d.Script("function LOC(s) return 'ui '..s end");
        d.Install();
        d.Command("UI_TrackUnit WorldCamera",false);
        d.Command("UI_TrackUnit");
        d.Command("UI_TrackUnit missing worldcamera MiniMap");
        d.Command("ui_trackunit WorldCamera miniMAP");
        d.Command("UI_TrackUnit Tactical Tactical");
        d.Command("UI_TrackUnit WorldCamera missing Tactical");
        d.Command("UI_TrackUnit WorldCamera");
        d.Command("UI_TrackUnit WorldCamera");
        d.Remove(3);
        d.Command("UI_TrackUnit WorldCamera Tactical");
        d.Remove(2);
        d.Command("UI_TrackUnit Tactical");
        std::puts("");
    }
}
} // namespace worldselect
