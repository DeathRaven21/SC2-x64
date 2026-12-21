#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace unitspawnlua {
using U=unsigned;
inline constexpr char init[]=R"lua(
created={} data={speed=3.25}
function request(n)
    local id=n%2==0 and "sCAfFoLD" or "/units/Under_Construction_01"
    local name=n%4==0 and "ARMY_1" or 1
    local layer=({"Land","Water","Sub","Air","Seabed","Orbital","Hover","None",false,2})[n%11+1]
    local args=({data,13,false})[math.floor(n/4)%4+1]
    local x=n%19+.375
    local y=7-n%16
    local z=n%67*.125
    local a=(n%53-20)*.25
    local b=(n%43-17)*.0625
    local c=n%89*.375
    local d=n%23*.015625
    if n%3==0 then a,b,c,d=0,0,0,0 end
    if n%13==0 then a,b,c,d=-0.0,0,0,0 end
    local unit
    if n%5==0 then
        unit=CreateUnit(id,name,x,y,z)
    else
        unit=CreateUnit(id,name,x,y,z,a,b,c,d,layer,args)
    end
    assert(unit==created)
    assert(CreateUnitHPR(id,name,x,y,z,a,b,c,args)==created)
end
)lua";
inline void Show(const std::string& name,const void* pose,bool f24,bool f25,int layer,bool f30,
                 int args) {
    std::printf(" %s %d%d/%d/%d/%d",name.c_str(),int(f24),int(f25),layer,int(f30),args);
    U words[7];
    std::memcpy(words,pose,sizeof words);
    for (U v:words) std::printf(" %x",v);
}
template<class Driver> int Cases(int argc,char** argv) {
    Driver d;
    int count=argc>1?std::atoi(argv[1]):512;
    for (int i=0;i<count;++i) {
        std::printf("%d",i);
        d.RunCase("request("+std::to_string(i)+")");
        std::puts("");
    }
    return 0;
}
} // namespace unitspawnlua
