#pragma once
#include "camregion_fixture.h"
#include "scm_fixture.h"

namespace camtrack {
using namespace camregion;
inline void Skeleton() {
    scmtest::Generate(7);
    // Numeric input must select the bone named "2", which is at index 0.
    std::memcpy(scmtest::file.data()+64,"2",2);
}
inline gpg::Vector3 Position(int i,int j) {
    return {float(50+i%41+7*j),1.25f+.5f*j,float(32+i%67+19*j)};
}

template<class Runner> int Test(int argc,char** argv) {
    int count=argc>1?std::atoi(argv[1]):1024;
    Skeleton();
    Runner h;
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
            c:UseAbsoluteCoords(true)
            c:MoveToRegion({x0=17,y0=76,x1=89,y1=104})
            c:UseAbsoluteFOV(true)
            c:SnapTo({32,4,66},{.125,.75,0},51,63)
            c:NoseCam(101,.0625,77,1,.5)
            seconds=i%4==0 and 0 or .125*(1+i%11)
            zoom=21+i%79
            id=({'101',102,'103abc','  +101','99999','104'})[1+i%6]
            ids={103,id,104,102,102,'missing'}
            if i%3==1 then ids[7]=101 end
            if i%11==7 then ids={} end
        )");
        step("c:TrackEntities(ids,zoom,seconds)");
        step("c:TargetEntities({id,999},zoom+2,seconds*.5)");
        step("c:TrackEntities({102,101,103,103})");
        step("c:TargetEntities({103,'102'},zoom)");
        step("c:TrackEntities({},0,0)");
        step(R"(
            bone=({'joint_3','JOINT_3','joint_0','absent',2,'2','joint_1',false})[1+i%9]
            c:NoseCam(101,.125*(i%11-5),zoom,seconds,seconds*.75,bone)
        )");
        step("c:NoseCam(id,.25,zoom,seconds,.25,'joint_1')");
        step("c:NoseCam('999')");
        step("c:TrackEntities({103,'101',103},50,0)");
        h.Expire();
        step("c:TrackEntities({999,101,104},30,.5)");
        step("c:TrackEntities({101,102,103},63,.5)");
        h.Session(false);
        step("c:TargetEntities({103},4,8) c:NoseCam(102) c:TrackEntities({103},22,.5)");
        h.Session(true);
        step("c:NoseCam(102)");
        h.Finish();
    }
    return 0;
}
} // namespace camtrack
