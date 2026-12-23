#pragma once
#include "../src/moho/WorldViewTracking.h"

namespace stockplay {
// This player creates its own camera and PC HUD instead of CUIWorldView
// and HudTop. Use the same primary listener, released before the scene.
class PlayerTracking {
    Moho::ui::Control* indicator=nullptr;
public:
    PlayerTracking()=default;
    PlayerTracking(const PlayerTracking&)=delete;
    PlayerTracking& operator=(const PlayerTracking&)=delete;
    void Bind(Moho::CameraImpl& camera,lua_State* L,Moho::ui::Control& control) {
        auto& watch=Moho::WorldViewTracking::Get();
        watch.Attach(camera,L);
        watch.indicator=indicator=&control;
    }
    ~PlayerTracking() {
        if (!indicator) return;
        auto& watch=Moho::WorldViewTracking::Get();
        if (watch.indicator==indicator) watch.Reset();
    }
};
} // namespace stockplay
