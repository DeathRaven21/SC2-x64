#pragma once
#include "gsmmap_fixture.h"

namespace scgamemap {
using gsmmap::Byte;
using gsmmap::U;
using gsmmap::Check;
using gsmmap::Trial;
inline bool Active(Trial t) { return t.i%5!=2; }
inline U Size(Trial t) { return t.i%503==0?259:t.Size(false); }
inline bool Human(Trial t,U n) { return (n+t.i*3)%5<3; }
inline bool Observer(Trial t,U n) { return (n+t.i)%7==3; }
inline std::string Label(Trial t,U n) {
    return (n%2?"A longer player label ":"P")+std::to_string(t.i*10+n);
}
inline void Report(bool ok,Byte starts,Byte humans,U size) {
    std::printf(" %d %u %u %u",int(ok),U(starts),U(humans),size);
}
inline void Row(Byte key,U id,Byte slot,Byte start,bool human,bool observer,const std::string& name) {
    std::printf(" %u=%u.%u.%u.%u.%u[%s]",U(key),id,U(slot),U(start),U(human),U(observer),name.c_str());
}
} // namespace scgamemap
