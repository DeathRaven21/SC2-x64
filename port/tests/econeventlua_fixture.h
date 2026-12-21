#pragma once
#include "econevent_fixture.h"
#include <string>

namespace econeventlua {
using namespace econevent;
inline constexpr char source[]=R"(
unit={}
assert(type(moho.EconomyEvent)=='table')
assert(type(moho.EconomyEvent[1])=='table')
function Report(x)
    local ok,e=pcall(probe,x)
    if ok then return "OK" end
    if string.find(e,'destroyed') then return "expired" end
    if string.find(e,'Incorrect') then return "wrong" end
    if string.find(e,'Expected') then return "missing" end
    return "?"
end
function Start(n)
    log=''
    function progress(owner,fraction)
        assert(owner==unit)
        log=log..'['..fraction..']'
    end
    if n%5==0 then
        a=CreateEconomyEvent(unit)
    elseif n%5==1 then
        a=CreateEconomyEvent(unit,'27.75',false,'0.3',progress)
    elseif n%5==2 then
        a=CreateEconomyEvent(unit,9,3,-0.5,nil,progress)
    elseif n%5==3 then
        a=CreateEconomyEvent(unit,{},8,0.25,progress)
    else
        a=CreateEconomyEvent(unit,n*1.5,7,n%17/10,progress)
    end
    b=CreateEconomyEvent(unit,n+0.5,n%23,(n%8+1)/10,progress)
    assert(getmetatable(a)==moho.EconomyEvent and getmetatable(b)==moho.EconomyEvent)
    assert(not EconomyEventIsDone(a) and not EconomyEventIsDone(b))
end
function RemoveFirst()
    log=log..tostring(EconomyEventIsDone(a))..tostring(EconomyEventIsDone(b))
    RemoveEconomyEvent(false,a)
    log=log..Report(a)..Report(b)
end
function Finish()
    log=log..tostring(EconomyEventIsDone(b))
    RemoveEconomyEvent(unit,b)
    log=log..Report(b)..Report(unit)..Report({})
end
)";
template<class Driver> int Run(int argc,char** argv) {
    U n=argc>1 ? U(std::atoi(argv[1])):512;
    Driver driver;
    for (U i=0;i<n;++i) {
        std::printf("%u ",i);
        driver.Run("Start("+std::to_string(i)+")");
        for (U j=0;j<i%14+1;++j) {
            if (j==i%5) driver.Run("RemoveFirst()");
            driver.Step((i+j)%4);
        }
        if (i%5>=i%14+1) driver.Run("RemoveFirst()");
        driver.Run("Finish()");
        driver.Clear();
    }
    return 0;
}
} // namespace econeventlua
