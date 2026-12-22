#pragma once
#include "commanddraw_fixture.h"

namespace worldselect {
constexpr const char* labelScript=R"lua(
result=''
function import(path)
    assert(path=='/lua/user/prefs.lua')
    return {GetOption=function(key)
        result=result..key
        return enabled
    end}
end
)lua";
struct LabelPlan : DrawPlan {
    unsigned when,now;
    float limit,descent;
    bool enabled;
    explicit LabelPlan(U i) : DrawPlan(i) {
        constexpr U delays[]{0,1,9,10,15,599,600,601,1199,36001,0xffffffffu,0x80000000u,
                             0x7fffffffu,0x7fffffc0u,0x0fffffe2u};
        now=i%3==1?~0u-i%128:i*31;
        when=now+(i%2?delays[(i/2)%15]:i*13);
        limit=i%7==0?80.f:i%7==1?-100.f:float(int(i%17)-9)*.25f;
        descent=(i%14)*.75f;
        enabled=i%5!=2;
        if (i%8==0) {
            position[1][0]=4.125f;
            position[1][1]=2.f;
            position[1][2]=8.125f;
            position[1][3]=1.f;
            extent=0;
        }
    }
};
} // namespace worldselect
