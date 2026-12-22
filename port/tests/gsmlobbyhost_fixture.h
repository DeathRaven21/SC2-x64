#pragma once
#include "gsmhost_fixture.h"

namespace gsmlobbyhost {
using gsmhost::U;
using gsmhost::Byte;
using gsmhost::Check;
using gsmhost::Bits;
using gsmhost::Input;
using Id=std::uint64_t;
struct Trial {
    Input t;
    U Phase() const { constexpr U phase[]={0,1,2,4,0,2};return phase[t.i%6]; }
    bool Live() const { return t.i/2%4!=3; }
    bool Existing() const { return t.i/5%2; }
    bool EarlyRelease() const { return t.i/9%2; }
};
inline void Closed() { std::printf(" close"); }
inline void Created() { std::printf(" create"); }
inline void Open() { std::printf(" connector"); }
inline void Joined(bool invite,U channel,Id session,Id id) {
    std::printf(" request%u.%u.%llx.%llx",invite,channel,(unsigned long long)session,(unsigned long long)id);
}
inline void State(U phase,bool manager,bool queued,bool connector) {
    std::printf(" =%u.%u.%u.%u",phase,manager,queued,connector);
}
inline void Candidate(U id,Byte slot,bool ready,Byte army,U rating) {
    std::printf(" p%u.%u.%u.%u.%08x",id,slot,ready,army,rating);
}
} // namespace gsmlobbyhost
