#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <string>

namespace attackforms {
using U=std::uint32_t;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr char setup[]=R"(
local a,b=moho.CAiAttackerImpl_methods,moho.IEffect
assert(a~=b and a.__index==a and b.__index==b and a.__gc==b.__gc)
assert(a.visit==nil and b.visit==nil)
a.visit=0
b.visit=3
owner={} victim={}
function change(i)
    result=''
    a.visit=a.visit+i+1
    b.visit=b.visit+2
    if i%3==0 then owner.OnAttackerSetDesiredTarget=false
    elseif i%3==1 then owner.OnAttackerSetDesiredTarget=nil
    else owner.OnAttackerSetDesiredTarget=function(self,t)
        assert(self==owner)
        result=result..(t==victim and 'E' or t==nil and 'N' or '?')
    end end
end
function query()
    assert(a==moho.CAiAttackerImpl_methods and b==moho.IEffect)
    result=result..':'..a.visit..'/'..b.visit
end
)";
template<class Driver> int Cases(int count) {
    for (U i=0;i<U(count);) {
        Driver driver;
        driver.Apply();
        driver.Run(setup);
        driver.Attach();
        for (U j=0;j<9 && i<U(count);++j,++i) {
            driver.Run("change("+std::to_string(i)+")");
            if (i&2) driver.Apply();
            for (U k=0;k<=i%5;++k) driver.Notify((i+k)%2);
            driver.Run("query()");
            driver.Show();
        }
        driver.Failure();
    }
    return 0;
}
} // namespace attackforms
