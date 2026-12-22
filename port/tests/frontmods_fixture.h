#pragma once
#include <cstdio>
#include <cstdlib>
#include <string>

namespace frontmods {
using U=unsigned;
inline void Check(bool ok) { if (!ok) std::abort(); }
constexpr auto setup=R"lua(
function make(i)
    reads,writes=0,0
    root=setmetatable({existing=0},{__newindex=function(t,k,v)
        writes=writes+1
        rawset(t,k,v)
    end})
    value=({false,true,-1.5,0,'hello',root,{},function() end})[i%9+1]
    rawset(_G,'__active_mods',i%2==0 and {} or nil)
end
function import(path)
    assert(path=='/lua/system/mods.lua')
    reads=reads+1
    return { GetOfficialDLCModForSession=function(...)
        assert(select('#',...)==0)
        reads=reads+10
        return value,'ignore'
    end }
end
function report()
    result=table.concat({type(__active_mods),tostring(__active_mods==value),
                        tostring(root.absent==value),tostring(root.existing==value),
                        tostring(reads),tostring(writes)},' ')
end
)lua";
template<class Probe> int Run(int argc,char** argv) {
    Probe probe;
    probe.Script(setup);
    U n=argc>1?U(std::atoi(argv[1])):256;
    for (U i=0;i<n;++i) {
        probe.Script("make("+std::to_string(i)+")");
        probe.Assign("absent");
        probe.Assign("existing");
        std::printf("%u",i);
        for (bool load:{bool(i&1),true,false,false,true}) {
            probe.Update(load);
            probe.Script("report()");
            std::printf(" [%s]",probe.Result().c_str());
        }
        std::puts("");
    }
    return 0;
}
} // namespace frontmods