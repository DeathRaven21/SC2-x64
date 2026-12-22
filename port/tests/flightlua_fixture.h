#pragma once
#include "luavectors_fixture.h"
#include <cmath>

namespace flight {
using namespace luavectors;
struct Point { float x,y,z; };
struct Trial {
    Point launch,target,velocity,args;
    float gravity;
};
template<class Driver> int Cases(int argc,char** argv) {
    Driver vm;
    // At 0x89a72c the original adds the released reference's payload
    // as a float to Z. Only trials 10 and 11 expose that run-dependent
    // value. Check it separately and compare every other component.
    vm.CheckResidual();
    vm.Run(R"(
local meta=getmetatable(Vector())
local function capture(v,ok,...)
    assert(getmetatable(v)==meta and type(ok)=="boolean" and select('#',...)==0)
    return v,ok and 1 or 0
end
function shoot(residual)
    local flags={}
    local reckon=GetDeadReckonWithSpeed
    local fire=GetFiringVelocityWithHeight
    a,flags[1]=capture(reckon(k.x,launch,target))
    b,flags[2]=capture(reckon(k.x,launch,target,velocity))
    c,flags[3]=capture(reckon(k.x,launch,target,velocity,k.z))
    d,flags[4]=capture(reckon(k.x,launch,target,nil,k.z))
    e,flags[5]=capture(reckon('7.25',launch,target,velocity,nil))
    f,flags[6]=capture(fire(launch,target,k.y))
    g,flags[7]=capture(fire(launch,target,k.y,k.z))
    h,flags[8]=capture(fire(launch,target,k.y,nil,k.z))
    j,flags[9]=capture(fire(launch,target,'0.0625',2,nil))
    if residual then
        b.z=checkz(b.z)
        c.z=checkz(c.z)
        if flags[5]==1 then e.z=checkz(e.z) end
    end
    first=Vector(flags[1],flags[2],flags[3])
    second=Vector(flags[4],flags[5],flags[6])
    third=Vector(flags[7],flags[8],flags[9])
end
)");
    floats::Random random{0x89a2b0};
    auto point=[&] { return Point{random.Value(),random.Value(),random.Value()}; };
    int count=argc>1 ? std::atoi(argv[1]):4096;
    for (int i=0;i<count;++i) {
        Trial t{point(),point(),point(),point(),random.Value()};
        t.args.y=std::fabs(t.args.y);
        switch (i%32) {
        case 0: t={};break;
        case 1: t.target=t.launch;break;
        case 2: t.args.x=0;break;
        case 3: t.args.z=0;break;
        case 4: t.gravity=0;break;
        case 5: t.args.y=-128;break;
        case 6: t.velocity={t.args.x,1,0};break;
        case 7: t.velocity={0,0,0};break;
        case 8: t.target.x=t.launch.x;t.target.z=t.launch.z;break;
        case 9: t={{},{.001f,0,0},{},{1,0,4.9f},-4.9f};break;
        case 10: t={{},{.0010001f,0,0},{},{1,0,4.9f},-4.9f};break;
        case 11: t={{},{80,6,0},{-17,9,0},{8,.1f,4.9f},-4.9f};break;
        case 12: t={{},{80,6,0},{0,4,17},{8,1,4.9f},-4.9f};break;
        case 13: t={{},{0,1,0},{0,8,0},{1,0,1},1};break;
        case 14: t={{},{1e-7f,-1,1e-7f},{0,0,0},{1,0,1},1};break;
        case 15: t={{},{1e19f,1e-12f,1e19f},{},{1e9f,1e9f,1e9f},1e9f};break;
        case 16: t.args.x=0;t.target=t.launch;break;
        case 17: t.target.y=t.launch.y;t.args.y=0;break;
        }
        vm.Gravity(t.gravity);
        vm.Set("launch",XYZ,&t.launch);
        vm.Set("target",XYZ,&t.target);
        vm.Set("velocity",XYZ,&t.velocity);
        vm.Set("k",XYZ,&t.args);
        vm.Run(i%32==10 || i%32==11 ? "shoot(true)":"shoot(false)");
        for (auto* name:{"a","b","c","d","e","f","g","h","j","first","second","third"})
            vm.Print(name,XYZ);
        std::puts("");
    }
    return 0;
}
} // namespace flight
