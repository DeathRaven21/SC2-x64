#pragma once
#include "float_fixture.h"
#include <string>

namespace simrect {
using U=std::uint32_t;
struct Point { float x,y,z; };
struct Box { Point low,high; };
constexpr U count=44;
inline bool IsUnit(U i) { return i>0 && (i<28 || i%7==0); }
inline U Layer(U i) { return i<28 ? 0x100u:0x100u<<((i-28)%5); }
inline std::string Name(U i) { return "item"+std::to_string(i); }
inline std::string Init() {
    std::string init=R"(
function trial(x0,y0,x1,y1,n)
    result=''
    local function record(list)
        if not list then result=result..'/nil' return end
        result=result..'/'
        for _,e in ipairs(list) do result=result..e.code end
    end
    for _,f in ipairs({GetEntitiesInRect,GetUnitsInRect,GetReclaimablesInRect}) do
        assert(select('#',f(x0,y0,x1,y1))==1)
        record(f(x0,y0,x1,y1))
        record(f({x0=x0,y0=y0,x1=x1,y1=y1}))
        record(f(tostring(x0),y0,tostring(x1),y1,42))
        if n%4==0 then record(f()) end
        if n%4==1 then record(f(x0,y0)) end
        if n%4==2 then record(f({x0=x0,x1=x1})) end
    end
end
)";
    for (U i=0;i<count;++i)
        init+=Name(i)+"={code=string.char("+std::to_string(65+i)+")}\n";
    return init;
}
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    U trials=argc>1 ? U(std::atoi(argv[1])):512;
    floats::Random random{0x894c10};
    for (U i=0;i<trials;++i) {
        auto coord=[&] { return float(random.Next()%192)*.25f+8.f; };
        for (U j=0;j<count;++j) {
            Point p{coord(),random.Value(),coord()};
            if (!j) p={1.f,0.f,1.f};
            float w=.25f+.25f*float(random.Next()%10);
            d.Update(j,p,{{p.x-w,p.y-w,p.z-w},{p.x+w,p.y+w,p.z+w}});
        }
        float x=coord(),z=coord(),x1=coord(),z1=coord();
        if (i%7==0) { x=z=-2.f; x1=z1=66.f; }
        if (i%7==1) { x=z=0.f; x1=z1=2.f; }
        if (i%7==2) { x=z=61.f; x1=z1=63.f; }
        if (i%7==3) { x1=x; z1=z; }
        char code[120];
        std::snprintf(code,sizeof(code),"trial(%.2f,%.2f,%.2f,%.2f,%u)",x,z,x1,z1,i);
        std::printf("%u %s\n",i,d.Run(code).c_str());
    }
    return 0;
}
} // namespace simrect
