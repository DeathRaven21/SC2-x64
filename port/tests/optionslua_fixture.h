#pragma once
#include "mainmenu_fixture.h"

namespace optionslua {
using mainmenu::Check;
using mainmenu::U;
constexpr char script[]=R"lua(
function update(n) result=result..' update='..tostring(n) end
function probe(i)
    result=''
    local key=i%5==3 and 'missing' or 'the_option_key_for_change'
    local values={4.7,0,-2.1,-9,4,'4',-2,'not a number'}
    local choice=values[i%8+1]
    local arguments={true,false,nil,0,'',false}
    local a=UIOptionsSetValue(key,choice,arguments[math.floor(i/3)%6+1])
    local b=UIOptionsSetValue(key,choice)
    local c=UIShowKeyBindings('binding'..i)
    result=result..' '..tostring(a)..' '..tostring(b)..' '..tostring(c)
end
)lua";
constexpr auto name="the_option_key_for_change";
constexpr int choices[]{0,4,-2,4};
inline void Show() { std::printf(" show"); }
template<class Probe> int Run(int argc,char** argv) {
    int trials=argc>1?std::atoi(argv[1]):512;
    Probe probe;
    for (int i=0;i<trials;++i) {
        auto text=probe.Eval(i,"probe("+std::to_string(i)+")");
        std::printf(" [%s]\n",text.c_str());
    }
    return 0;
}
} // namespace optionslua
