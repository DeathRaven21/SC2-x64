#pragma once
#include "camref_fixture.h"
#include "float_fixture.h"

namespace camregion {
using camref::Check;
using camref::U;
using floats::Print;
using floats::Bits;
constexpr int width=256,height=256;

template<class Heights> void Fill(Heights& h) {
    Check(h.Width()==width+1 && h.Height()==height+1);
    for (int z=0;z<=height;++z)
        for (int x=0;x<=width;++x)
            h.Data()[z*h.Width()+x]=(7*x+11*z+(x*z)%53)%2900;
    h.UpdateRanges({0,0,width,height});
}

constexpr const char* module=R"(
n=0
function import(path)
    if path=='/lua/system/CameraDefaults.lua' then
        return {CurrentCameraDefaults={NearZoom=18,FarZoom=-1,NearFOV=55,FarFOV=66,
          NearPitch=32,FarPitch=73,InitialHeading=2,MaxZoomMult=1.1,JoyCameraNearZoom=36}}
    end
    n=n+1
    assert(path=='/lua/camera/defaults/example.lua' or path=='/test.lua')
    if i%11==5 then return {} end
    return { Settings={NearZoom=14+i%9,FarZoom=84+i%97,NearPitch=16.125+i%12,
        FarPitch=61+i%13,NearFOV=49+i%16,FarFOV=64+i%7,InitialHeading=(i%17-8)*.0625,
        MaxZoomMult=.875+(i%23)*.015625,JoyCameraNearZoom=27+i%17} }
end
)";

template<class Host> int Run(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):1024;
    Host h;
    auto step=[&](const std::string& script) {
        h.Script(script);
        h.Record();
        std::puts("");
    };
    for (int i=0;i<count;++i) {
        h.Start(i);
        Print(U(i));
        step("i="+std::to_string(i)+R"(
            c=GetCamera('WorldCamera')
            c:UseGameClock()
            c:Reset()
            c:UseAbsoluteCoords(true)
            -- MoveToRegion writes the otherwise unspecified selection box.
            -- An explicit lens also seeds targetFov before the optional call.
            c:MoveToRegion({x0=45,y0=61,x1=77,y1=103})
            c:UseAbsoluteFOV(true)
            c:SnapTo({50,5,55},{.25,.5,0},45,55)
            c:UseAbsoluteFOV(i%4==0)
            c:SnapTo({31+i%64,5.5,61+i%33},{.1875*(i%11-5),.375+(i%7)*.0625,0},37+i%77,55)
            dt=i%3==0 and 0 or .125*(1+i%9)
            r={x0=i%67+(i%8)*.125, y0=i%58-(i%5)*.25, x1=85+(i*3)%83, y1=66+(i*7)%67}
            if i%13==2 then r.x0,r.x1=r.x1,r.x0 end
            if i%13==3 then r.y1=r.y1+65536 end
            if i%13==4 then r.x0=-12.5 end
            if i%13==5 then r.x1=r.x1+32768 end
        )");
        step("c:MoveToRegion(r,dt)");
        step("c:SetTargetZoom(99+i%39) z=i%7==0 and -1 or i%201 "
             "path=i%2==1 and '/test.lua' or '/lua/camera/defaults/example.lua' "
             "c:RevertToDefault(dt,z,path,'Settings')");
        step("c:MoveToRegion({x0=58,y0=17,x1=86,y1=89})");
        step("c:RevertToDefault(0,-1,path,'Settings') assert(n==2)");
        step("c:Reset()");
        h.Finish();
    }
    return 0;
}
} // namespace camregion
