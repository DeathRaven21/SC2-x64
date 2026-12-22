#pragma once
#include "maui_host.h"
#include "float_fixture.h"

namespace viewowner {
using mauitest::U;
using mauitest::Check;
using floats::Print;

inline constexpr char script[]=R"(
local lazy=import
function import(path)
    if path=='/lua/ui/controls/worldview.lua' then
        if i%31==11 then return nil end
        if i%9==2 then return {} end
        if i%31==1 then return {WorldViewParams=false} end
        local t={cam_AllowPivot=i%4==1,cam_AutoResetPivot=i%7>3,
            ui_DisableCursorFixing=i%5==1,ui_ExtractSnapTolerance=1.5+i%41,
            ui_SelectTolerance=2.75+i%13,ui_ZoomLowerBound=52.375+i%386,
            joy_ClickEvent=(i%3==0 and 'click' or 'a sound event with a long name')}
        if i%3==1 then t.ui_SelectTolerance=nil;t.cam_AutoResetPivot=nil;t.joy_ClickEvent=nil end
        return {WorldViewParams=t}
    elseif path=='/lua/system/CameraDefaults.lua' then
        if i%31==13 then return nil end
        if i%9==4 then return {} end
        if i%31==8 then return {CurrentCameraDefaults=false} end
        local t={NearZoom=18,FarZoom=-1,NearFOV=55,FarFOV=66,NearPitch=32,FarPitch=73,
            InitialHeading=2,MaxZoomMult=1.1,JoyCameraNearZoom=36,KeyboardPanSpeed=512+i%71,
            KeyboardPanAccelerateMultiplier=.5+i%5,KeyboardRotateSpeed=15.25+i%19,
            KeyboardRotateAccelerateMultiplier=1.5+i%7}
        if i%3==2 then t.KeyboardPanSpeed=nil;t.KeyboardRotateAccelerateMultiplier=nil end
        return { CurrentCameraDefaults=t }
    end
    return lazy(path)
end
top={}
)";

struct Plan {
    U n;
    int Head() const { return n%2; }
    int Priority() const { return int(n%87)-37; }
    bool Mini() const { return n&4; }
    bool Pad() const { return n&2; }
    int Profile() const { return int(n%15)-4; }
    int Sticky() const { return int(n%4)-1; }
    const char* Name() const {
        const char* names[]{"WorldCamera","MiniMap","WORLDcamera","Camera_name_longer_than_a_word","Other"};
        return names[n%5];
    }
    const char* Track() const { return n%2?"WorldCamera":"a long camera name requiring storage"; }
    float LOD() const { return .5f+.125f*(n%18); }
    int Preference(const char* key,int fallback) const {
        std::printf(" %s=%d",key,fallback);
        if (!std::strcmp(key,"profile.current")) return Profile();
        if (std::strstr(key,"reticle_drift_enable")) return int(n%5)-2;
        if (std::strstr(key,"sticky_distance_enable")) return Sticky();
        return fallback;
    }
};
template<class Probe> void Run(Probe& host,unsigned count) {
    for (U i=0;i<count;++i) {
        host.Create(Plan{i});
        host.Trace();
        host.Release();
        std::puts("");
    }
}
} // namespace viewowner
