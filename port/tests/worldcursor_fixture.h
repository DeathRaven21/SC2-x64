#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace worldcursor {
using U=std::uint32_t;
constexpr const char* setup=R"lua(
result=''
function import(path)
    assert(path=='/lua/ui/uimain.lua')
    return {StartCursorText=function(x,y,text,color,seconds,centered)
        result=x..','..y..'/'..text..'/'..color..'/'..seconds..'/'..tostring(centered)
    end}
end
)lua";

struct Plan {
    float xy[2],seconds;
    U color;
    bool centered;
    const char* text;
    explicit Plan(U i) {
        xy[0]=float(int(i%12)-4)*.25f;
        xy[1]=float(int(i%17)-8)*2.f;
        seconds=float(int(i%16)-2)*.5f;
        color=i%3==0?0xff00ff00u:i*0x421053u;
        centered=i%2;
        text=i%4==0?"<LOC Engine0012>Patrol Initiated to location!":
             i%4==1?"short":i%4==2?"":"marker / route: 25%";
    }
};
} // namespace worldcursor
