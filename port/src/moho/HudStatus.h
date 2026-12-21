#pragma once
#include "Economy.h"
#include <string>

namespace Moho::ui {

// Persistent text for PC scene 'hud'. The resource counters and the clock
// update on different schedules (0xbe422a and 0xbe44e1 in the player HUD).
struct HudStatus {
    std::string clock;
    std::string energy,mass,energyRate,massRate,units,research;
    unsigned energyColor=~0u,massColor=~0u,unitColor=~0u;
    float progress=0;

    void Update(int tick,float fraction,const SEconTotals* economy,
                float used,float cap,unsigned fullColor,bool refresh);
};
} // namespace Moho::ui
