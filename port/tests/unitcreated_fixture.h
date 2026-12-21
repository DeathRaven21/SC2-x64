#pragma once
#include "materialize_fixture.h"

namespace materialize {
inline constexpr char spawnScript[]=R"(
payload={key=17}
actor.OnCreate=function(self,value)
    if self==actor then result=result..(value==payload and "P" or value==nil and "N" or "?") end
end
actor.OnStartBeingBuilt=function(self,other,layer)
    if self==actor then result=result.."S"..(other and other.label or "N")..layer end
end
)";
template<class Driver> int SpawnCases(int argc,char** argv) {
    U n=argc>1?std::atoi(argv[1]):1024;
    for (U i=0;i<n;++i) {
        anires::sequence=i;
        Sample sample(i);
        sample.building=false;
        Driver d(sample);
        d.Spawn(i);
        d.Trace();
    }
    return 0;
}
} // namespace materialize
