#pragma once
#include "camregion_fixture.h"

namespace camconsole {
using namespace camregion;
constexpr const char* names[]={"UI_ResetView","cam_SetLOD","DumpCamera","ReloadCameraDefaults"};

template<class Host> int RunCommands(int argc,char** argv) {
    const int count=argc>1?std::atoi(argv[1]):512;
    Host h;
    for (auto name:names) h.Describe(name);
    auto show=[&](const std::string& command) {
        h.Execute(command.c_str());
        h.Record();
        std::puts("");
    };
    for (int i=0;i<count;++i) {
        Print(U(i));
        for (auto cmd:{"UI_ResetView WorldCamera","cam_SetLOD WorldCamera 1","DumpCamera","ReloadCameraDefaults"})
            h.Execute(cmd);
        h.Start(i);
        h.Script("i="+std::to_string(i)+R"(
            c=GetCamera('WorldCamera')
            c:UseGameClock()
            c:UseAbsoluteCoords(true)
            c:MoveToRegion({x0=40,y0=12,x1=78,y1=96})
            c:UseAbsoluteFOV(true)
            c:SnapTo({50+i%52,1+i%19,60+i%78},{.0625*(i%35-15),.125*(i%13),0},20+i%87,65)
            function import(path)
                assert(path=='/lua/system/CameraDefaults.lua')
                n=n+1
                return {CurrentCameraDefaults={FarPitch=53+i%16,FarFOV=40+i%38,InitialHeading=.25*(i%7-3)}}
            end
        )");
        show("DumpCamera");
        show("UI_ResetView");
        show("cam_SetLOD WorldCamera");
        show("cam_SetLOD worldcamera 2");
        const char* lod[]={"0.5","1.25","-3","0","12e-2","not_a_number","1.23456tail","-0.00075"};
        show(std::string("cam_setlod WorldCamera ")+lod[i%8]+" ignored");
        show("cam_SetLOD WorldCamera "+std::to_string(i%1024)+".03125");
        show("UI_ResetView Unknown worldcamera");
        show("UI_ResetView missing WorldCamera WorldCamera");
        show("dumpcamera ignored");
        show("ReloadCameraDefaults");
        h.Script("assert(n==1)");
        show("DumpCamera");
        show("UI_ResetView WorldCamera");
        h.Finish();
    }
    return 0;
}
} // namespace camconsole
