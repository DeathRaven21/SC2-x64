#pragma once
#include <string>
#include <cstdio>
#include <cstdlib>

namespace rulescript {
inline void Require(bool ok) { if (!ok) std::abort(); }
template<class Driver> int Run(int n) {
    Driver d;
    for (int i=0;i<n;++i) {
        d.Begin(i%2);
        d.Run("function import(name) return {GetDefaultPlayerOptions=function() return {source=name,v="
              +std::to_string(i)+"},'ignored' end} end "
              "__active_mods={{shadowdir='/a/'},{shadowdir='/b/'}} "
              "BlueprintLoaderUpdateProgress() "
              "LOG('prefix ',GetNonShadowedBlueprintSource('here/a/after/b/')) "
              "_ALERT('plain ',GetNonShadowedBlueprintSource('unchanged')) "
              "keep={42} weak=setmetatable({keep,{2}},{__mode='v'})");
        d.Defaults();
        d.Collect();
        d.Run("LOG(opts.source,'#',opts.v,' ',weak[1][1],' ',weak[2]==nil)");
        d.End();
        d.Reset();
        d.Run("LOG('reset ',opts==nil,' ',__active_mods==nil,' ',BlueprintLoaderUpdateProgress==nil)");
    }
    return 0;
}
}
