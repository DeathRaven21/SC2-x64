#pragma once
#include "simfields_fixture.h"

namespace simresume {
using simfields::U;
using simfields::Check;
struct Record : simfields::Record {
    explicit Record(U i) : simfields::Record{i} {}
    bool Skip() const { return (i%6)>=2; }
    U Elevation() const { return 123+i%20000; }

    std::string Gate() const {
        static const char* values[]{"nil","false","true","0","''","{}"};
        // Delete import when authorizing the write, leaving just one
        // scalar in the stream after the ResetSyncTable callback.
        return std::string("local v=")+values[i%6]+
            " import=function(name)"
            " if name~='/lua/sim/cinematics.lua' then wrong() end"
            " return {IsOpEnded=function() if v then local old=v v=false return old end"
            " import=nil return v end} end";
    }
    std::string Post() const {
        return "import=function(name)"
            " if name~='/lua/SimSync.lua' then wrong() end"
            " return {SyncPlayableRect=function(r)"
            " if r.x0=="+std::to_string(Low())+" and r.y0==2 and r.x1==54 and r.y1==29"
            " and stamp=="+std::to_string(Tick()+1)+" then status=1 end end} end"
            " OnPostLoad=function() if status==1 then status=2 end end";
    }
};
} // namespace simresume
