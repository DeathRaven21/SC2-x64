#pragma once
#include "buildcheck_fixture.h"
#include <string>

namespace aiorders {
using U=std::uint32_t;
inline void Show(U value) { placement::Word(value); }
constexpr char init[]=R"(
brain={} other={} builder={}
setmetatable(brain,{__index=moho.aibrain_methods})
function orders(i,angle)
    local pos={8,8,angle}
    if i%2==1 then pos[4]=i/2 pos[5]=-3.75 end
    if i%3==1 then pos[1]=3 pos[2]=2 end
    if i%13==8 then pos[1]=-3.875 end
    local v=pos
    if i%3==0 then v=brain:BuildStructure(builder,"test",pos)
    else
        local flag=i%3==1
        v=brain:BuildStructure(builder,"test",pos,flag)
        pos=flag
    end
    local count=(i%5)+0.9
    if i%7==1 then count=-2 elseif i%7==2 then count='3' end
    local name="test"
    if i%11==7 then name=10 end
    local t=brain:BuildUnit(builder,name,count)
    result=tostring(v==pos).."/"..tostring(t==count).."/"..type(t)
end
)";
struct Data : buildcheck::Board {
    U trial;
    bool alternate,single,found,builder,full,dead;
    std::string script;
    explicit Data(U i) : Board(i),trial(i),alternate((i&2)!=0),single(i%7==3),
        found(i%11!=5),builder(i%9!=4),full(i%15==11),dead(i%19==17) {
        primary={buildcheck::B(2+i%4),buildcheck::B(2+i/3%3),15,0,0,-50,50};
        layers=15;
        variation=5;
        mobile=0;
        active=false;
        restriction=1;
        blockX=-1;
        std::fill_n(skirt,4,0.f);
        std::fill_n(heights,17*17,std::uint16_t(256+i));
        noMass=false;
        fill=i%23==3;
        mask=0;
        area={6,6,10,10};
        script="orders("+std::to_string(i)+","+std::to_string((int(i*337%1452)-726)*.5f)+")";
    }
};
inline void Row(U step,const std::string& result,int finds,const std::string& lookup,
                U main,U alternate,U wakes,U stamps,U count) {
    std::printf("%u %s %d %s %u %u %u %u %u ",step,result.c_str(),finds,lookup.c_str(),
        main,alternate,wakes,stamps,count);
}
template<class Driver> int Cases(int n) {
    Driver d;
    for (int i=0;i<n;++i) {
        Data q(i);
        d.Step(q);
        std::puts("");
    }
    return 0;
}
} // namespace aiorders
