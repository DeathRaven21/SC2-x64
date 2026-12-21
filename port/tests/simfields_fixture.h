#pragma once
#include "simowners_fixture.h"

namespace simfields {
using anires::U;
using anires::Check;

struct Record {
    U i;
    unsigned Version() const { return i%4==0 ? 1:2; }
    simowners::Record Owners() const { return {i*32+31}; }
    unsigned Tick() const { return (i*73531)%3783; }
    unsigned Sequence() const { return i*0x87bb3du; }
    unsigned Low() const { return i%7; }
    U Count() const { return (i/7)%6; }
    bool Cheats() const { return (i&1)!=0; }
    bool Stopped() const { return (i&2)!=0; }
    std::string Script(bool read) const {
        // Run the real pre-archive callback in an isolated global table.
        // Its only remaining entry is the scalar used to verify loading.
        return "local t={} t.ResetSyncTable=function() t.ResetSyncTable=nil t.stamp="+
               std::to_string(read ? 0:Tick()+1)+" end setfenv(0,t)";
    }
    std::string Verify() const {
        return "if stamp~="+std::to_string(Tick()+1)+" or ResetSyncTable then missing() end";
    }
};
} // namespace simfields
