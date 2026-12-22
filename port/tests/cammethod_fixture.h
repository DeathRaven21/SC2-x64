#pragma once
#include "camref_fixture.h"
#include "float_fixture.h"
#include <string>

namespace cammethods {
using camref::Check;
using camref::U;
using floats::Print;
using floats::Bits;
// Read back the VM's float slots directly, including the sign of zero.
inline constexpr const char* results[]{"r1","r2","r3","r4","r5","r6","r7","r8","r9","r10","r11","r12","r13"};
struct Trial {
    U n;
    bool Controller() const { return (n&1)!=0; }
    float Yaw() const { return .03125f*(int(n%147)-73); }
    float Pitch() const { return .125f+float(n%19)*.0625f; }
    float Lens() const { return .75f+float(n%11)*.0625f; }
    float Distance() const { return 45.5f+float(n%131); }
    float Time() const { return float(1+n%33)*.25f; }
    float Width() const { return float(480+(n%17)*16); }
    float Speed() const { return (n%5)?float(n%13)*.125f:0; }
    bool SpinPitch() const { return (n&2)!=0; }
    std::string Init() const {
        return std::string("c=GetCamera('WorldCamera') assert(c==current) setmetatable(c,methods)\n")
            +"n="+std::to_string(n)+" dt="+std::to_string(Speed())+"\n"
            +"p={13+n%97, 12.125-n%17, 48+n%39} h={-.03125*(n%75),.3125+(n%17)*.0625,n%7}\n"
            +"if n%75==1 then h[1]=-6.2831854820251465 end\n"
            +"function read() local x,y,z,d=GetCameraPositionAndZoom() local v=c:GetFocusPosition()\n"
            +"local s=c:SaveSettings() assert(s.Focus[1]==v[1] and s.Focus[2]==v[2] and s.Focus[3]==v[3])\n"
            +"assert(s.Zoom==c:GetZoom() and s.Zoom==d and c:GetMinZoom()==methods.GetMinZoom())\n"
            +"r1,r2,r3,r4,r5,r6,r7,r8,r9,r10,r11,r12,r13="
            +"x,y,z,d,GetCameraRotationAngle(),v[1],v[2],v[3],s.Pitch,s.Heading,c:GetMinZoom(),c:GetMaxZoom(),c:GetTargetZoom() end\n";
    }
};

template<class Host> void Exercise(Host& host,const Trial& t) {
    auto run=[&](const std::string& code) {
        host.Run(code+"\nread()");
        host.Record();
    };
    run(t.Init()+"c:UseAbsoluteCoords(true) c:HoldRotation() c:RevertRotation()");
    run("c:HoldRotation() c:UseGameClock() c:EnableEaseInOut() c:JoyStickDead(n%3==1) "
        "EnableReticleDrift(n%2==1) c:SetAccMode('FastInSlowOut') c:UseAbsoluteFOV(true) "
        "CameraSetMinNearClipNIS(1.5+(n%8)*.3125) c:SnapTo(p,h,50+n%78,65+n%11) saved=c:SaveSettings()");
    run("c:SetAccMode('slowinout') c:UseSystemClock() c:MoveTo({70,90,110},h,72,dt,55.625)");
    run("c:DisableEaseInOut() c:SetAccMode('Unknown') c:SetZoom(90+n%77,dt) c:JoyStickDead(0)");
    run("c:SetTargetZoom('87.125') c:Spin(-.125)");
    run("c:SetTargetZoom(95.75,-1.25) c:Spin(.5,3.25)");
    run("c:SetTargetZoom(104,-2.5,0) c:CameraZoom((n%17-8)*.25) c:CameraSpin((n%11-5)*12.5,(n%13-6)*7.5)");
    run("c:SetAccMode('linear') c:SetAbsoluteFOV(59.75,dt) c:JoyStickDead(false) EnableReticleDrift(nil)");
    run("c:RestoreSettings(saved) c:UseAbsoluteFOV(false) c:SetAbsoluteFOV(23)");
    run("c:SnapTo(p,h,68,42) c:MoveTo(p,h,63+n%52,dt,nil) c:JoyStickDead() CameraSetMinNearClipNIS('2.125')");
    run("c:UseAbsoluteFOV(true) c:SnapTo(p,h,88) c:MoveTo(p,h,89,dt) c:CameraSpin(13) c:RevertRotation()");
    host.Projection();
    host.Remove();
    host.Run("local a,b,z,d=GetCameraPositionAndZoom() assert(a==nil and b==nil and z==nil and d==nil) "
             "assert(GetCameraRotationAngle()==nil and not GetCamera('WorldCamera')) EnableReticleDrift(true)");
}

template<class Host> int Cases(int argc,char** argv) {
    const int n=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<n;++i) {
        Trial t{U(i)};
        Host host(t);
        std::printf("%u ",t.n);
        Exercise(host,t);
        std::puts("");
    }
    return 0;
}
} // namespace cammethods
