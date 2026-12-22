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
    local colors={"red","FFA90B","370023ff","ffeegg",true,123456,"White","bad","blue"}
    local color=colors[n%10+1]
    local a={x0,n%7-.75,y0}
    local b={x1,n%17*1.1,y1}
    if n%13==0 then b=a end
    if n%13==1 then a={0,0,0} b={0,1e-8,0} end
    local radius=n%11-3.75
    if n%17==0 then radius="1.25" end
    if n%17==1 then radius=nil end
    assert(select('#',DrawLine(a,b,color))==0)
    assert(select('#',DrawLinePop(a,b,color))==0)
    assert(select('#',DrawCircle(b,radius,color))==0)
    result=''
    local function record(list)
        if not list then result=result..'/nil' return end
        result=result..'/'
        for _,e in ipairs(list) do result=result..e.code end
    end
    local t={}
    local sizes={0,1,2,20,21,31,32,33,40,41,42,44,63,97}
    for i=1,sizes[n%#sizes+1] do t[i]=_G["item"..((i*7+n)%44)] end
    if n%3==0 then t[129]=item0 end
    if n%3==1 then t[5]=nil end
    record(SortEntitiesByDistanceXZ(a,t))
    record(SortEntitiesByDistanceXZ(b,t,42))
    record(SortEntitiesByDistanceXZ(a,{}))
    record(SortEntitiesByDistanceXZ({x=0,y=1,z=2},t))
    record(t)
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
            d.Flags(j,(i%5==1 && j%3==1) || i%31==2,i%5==2 && j%2);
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
        d.Draw();
        d.Sort({x,float(i),z},i%2);
        std::puts("");
    }
    return 0;
}
} // namespace simrect
