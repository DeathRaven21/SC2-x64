#pragma once
#include "camregion_fixture.h"

namespace objectivezoom {
using camregion::U;
using camregion::Check;

inline std::string Data(int i) {
    auto common="i="+std::to_string(i)+R"(
        c=GetCamera('WorldCamera')
        c:UseGameClock()
        c:Reset()
        c:UseAbsoluteCoords(true)
        c:MoveToRegion({x0=45,y0=61,x1=77,y1=103})
        c:UseAbsoluteFOV(true)
        c:SnapTo({50,5,55},{.25,.5,0},45,55)
        c:UseAbsoluteFOV(i%4==0)
        local p={13.7+i%57,4.5,17.25+i%91}
        local q={7.1+i%73,4.5,118+i%91}
        local r={x0=15.75+i%75,y0=18.5+i%77,x1=72.3+i%99,y1=115.125+i%83}
        if i%11==6 then r.x0,r.x1=r.x1,r.x0 end
        if i%17==7 then r.x1=r.x1+65536 end
        if i%23==2 then p[1]=-12.5 end
        if i%31==9 then r.y1=-18.75 end
        local targets=)";
    static const char* values[]{
        "{}", "{{Type='Other'}}", "{{Type='Position',Value=p}}", "{{Type='Area',Value=r}}",
        "{{Type='Position',TargetTag=11,Value=p},{Type='Position',TargetTag=2,Value=q}}",
        "{{Type='Position',TargetTag=9,Value=p},{Type='Position',TargetTag=3,Value=q}}",
        "{{Type='Position',Value=p},{Type='Area',Value=r},{Type='Position',TargetTag=8,Value=q}}",
        "{{Type='Timer',Time=18}}", "{{Type='Position',TargetTag=-3,Value=p}}",
        "{{Type='Position',TargetTag=3,Value=q},{Type='Position',TargetTag=9,Value=p}}"
    };
    return common+values[i%10]+" SetObjectives({alpha={targets=targets, title='Goal'}})";
}

template<class Probe> int Run(int argc,char** argv) {
    int n=argc>1?std::atoi(argv[1]):512;
    Probe p;
    for (int i=0;i<n;++i) {
        p.Start(i);
        p.Script(Data(i));
        p.Begin();
        std::printf("%d",i);
        for (int j=0;j<5;++j) {
            if (i%10==5 && j==1)
                p.Script("SetObjectivesUpdate({{tag='alpha',updateField='target',"
                         "updateData={Type='Position',TargetTag=9}}})");
            if (i%10==9 && j==2)
                p.Script("SetObjectivesUpdate({{tag='alpha',updateField='target',"
                         "updateData={Type='Position',TargetTag=3}}})");
            p.Select(j,i);
            p.Record();
        }
        std::puts("");
        p.Finish();
    }
    return 0;
}
} // namespace objectivezoom