#pragma once
#include "CameraImpl.h"

namespace Moho {
namespace ui { struct Control;class Scene; }

// The primary world camera owns its broadcaster. A second world view moves
// this listener to its camera, leaving the previous broadcaster intact.
class WorldViewTracking final : public Listener<const CameraTrackingEvent&> {
public:
    static WorldViewTracking& Get();                                           // 0x1092990
    void Attach(CameraImpl&,lua_State*);                                       // 0xc281c0
    void SetPanel(ui::Scene*);
    void Reset();                                                              // 0xc2b200
    void OnEvent(const CameraTrackingEvent&) override;                          // 0xc27ff0
    ui::Control* indicator=nullptr;                                            // tracking_bg
private:
    WorldViewTracking()=default;
    lua_State* state=nullptr;
};
} // namespace Moho
