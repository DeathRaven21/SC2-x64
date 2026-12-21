#include "SimMapArchive.h"
#include "ArchiveFields.h"
#include "STIMap.h"
#include "SimulationControl.h"
#include <algorithm>

namespace Moho {
void WriteMapAreas(gpg::WriteArchive& a,const STIMap& map,const SimControlState& state) {
    auto playable=map.PlayableArea();
    archive_fields::Field(a,playable);
    a.WriteUInt(unsigned(state.mSavedRects.size()));
    for (auto area:state.mSavedRects) archive_fields::Field(a,area);
}

void ReadMapAreas(gpg::ReadArchive& a,STIMap& map,SimControlState& state) {
    gpg::Rect2i playable{};
    archive_fields::Field(a,playable);
    map.SetPlayableArea(playable);

    unsigned count;
    a.ReadUInt(&count);
    auto& saved=state.mSavedRects;
    saved.resize(count);                                                       // 0x87f860
    for (auto& area:saved) archive_fields::Field(a,area);
    // A nonempty vector is republished on the next simulation frame. An
    // empty vector leaves any pending updates untouched.
    if (!saved.empty()) {
        state.mFrameRects.resize(saved.size());
        std::copy(saved.begin(),saved.end(),state.mFrameRects.begin());         // 0x889110
    }
}
} // namespace Moho
