#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace Moho::ui {

enum class ReplayAction { None, Pause, End, SpeedUp, SpeedDown, NormalSpeed };

// PC replay controls deliberately do not send orders to the recorded army.
struct ReplayControls {
    bool paused=false,ended=false;
    int speed=0;
    bool PlayVisible() const { return paused; }
    bool PauseVisible() const { return !paused; }
    bool EndVisible() const { return !ended; }
    bool EndLitVisible() const { return ended; }
    bool CanChangeTime() const { return !ended; }
    static int Limit(int level) { return std::clamp(level,-10,10); }          // 0xa82cb0
    bool Apply(ReplayAction action,unsigned button=1) {
        if (button!=1) return false;
        switch (action) {
        case ReplayAction::Pause: paused=!paused; break;                       // 0xbf7dd0
        case ReplayAction::End: ended=true; break;                            // 0xbf7ed0
        case ReplayAction::SpeedUp: if (speed<10) ++speed; break;              // 0xa82b90
        case ReplayAction::SpeedDown: if (speed>-10) --speed; break;           // 0xa82c50
        case ReplayAction::NormalSpeed: speed=0; break;                        // 0xa82bf0
        default: return false;
        }
        return true;
    }
    std::string SpeedText() const { return std::to_string(speed); }            // 0xbf7d00
    static std::string Clock(int tick,float fraction) {                        // 0xbf7a70
        // Match the original single-precision tick constant and the three
        // separate floor operations before formatting the clock.
        double value=(double(tick)+fraction)*double(.1f);
        float hours=float(std::floor(value*(1./3600.)));
        float used=hours*3600.f;
        double minutes=std::floor((value-used)*(1./60.));
        double seconds=std::floor(value-(minutes*60.+used));
        char buffer[48];
        std::snprintf(buffer,sizeof(buffer),"%02.0f:%02.0f:%02.0f",double(hours),minutes,seconds);
        return buffer;
    }
};

} // namespace Moho::ui
