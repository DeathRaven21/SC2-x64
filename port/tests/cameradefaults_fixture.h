#pragma once
#include "float_fixture.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace camdefaults {
using U=std::uint32_t;
using floats::Print;
inline constexpr const char* settings[]={
    "NearZoom","FarZoom","NearFOV","FarFOV","NearPitch","FarPitch","ZoomAmount",
    "ZoomSpeedSmall","ZoomSpeedLarge","SpinSpeed","PanSpeed","KeyPanSpeed","JoyPanSpeed",
    "MinSpinPitch","MaxZoomMult","SpinWithPitch","InitialHeading","ZoomToCursor",
    "FixedDistToCollisionMesh","JoyCameraZoomSpeed","JoyCameraNearPanRate",
    "JoyCameraMidPanRate","JoyCameraFarPanRate","JoyReticleDetatchDistance",
    "JoyPanAccelerateMultiplier","JoyCameraNearZoom"
};

inline std::string Script(int i) {
    std::string data="n=0; function import(k) n=n+1; assert(k=='/lua/system/CameraDefaults.lua'); ";
    if (i%17==0) return data+"return {CurrentCameraDefaults={InitialHeading=3.14159265,NearZoom=18,"
        "FarZoom=-1,NearFOV=60,FarFOV=60,NearPitch=30,FarPitch=70,ZoomAmount=.4,"
        "ZoomSpeedSmall=.5,ZoomSpeedLarge=5,SpinSpeed=360,PanSpeed=1,KeyPanSpeed=.56,"
        "JoyPanSpeed=2.15,MinSpinPitch=.1,MaxZoomMult=1.1,JoyCameraNearZoom=36}} end";
    if (i%17==1) return data+"return nil end";
    if (i%17==2) return data+"return {CurrentCameraDefaults='absent'} end";
    if (i%17==3) return data+"return setmetatable({}, {__index={CurrentCameraDefaults={NearZoom=352}}}) end";
    if (i%17==4) return data+"return {CurrentCameraDefaults=setmetatable({}, {__index={NearZoom=351}})} end";
    data+="return {CurrentCameraDefaults={";
    for (int j=0;j<26;++j) {
        if (i%17>5 && (j*13+i)%6<3) continue;
        data+=settings[j];
        data+='=';
        if (j==1) data+=i%3 ? "340" : "-1";
        else if (j==2 || j==3) data+=std::to_string(48+(i+j)%31);
        else if (j==4 || j==5) data+=std::to_string(27+(i+j)%17+j%2*28);
        else if (j==9) data+="'337.5'";
        else if (j==14) data+=i%2 ? "1.25" : "1.125";
        else if (j==16) data+=i%2 ? "1.75" : "-1.125";
        else if (j>=15 && j<24) {
            const char* values[]={"false","true","0","2.5","''"};
            data+=values[(i+3*j)%5];
        } else data+=std::to_string((j*29+i)%31+1)+".25";
        data+=',';
    }
    return data+"}} end";
}

template<class Run> int Cases(int argc,char** argv,Run& run) {
    int n=argc>1?std::atoi(argv[1]):256;
    for (int i=0;i<n;++i) {
        Print(U(i));
        run.ScriptText(Script(i));
        run.Load(i%3);
        run.Report();
        run.All(i%4);
        run.Report();
        run.Verify();
        std::puts("");
    }
    return 0;
}
} // namespace camdefaults