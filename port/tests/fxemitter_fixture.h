#pragma once
#include "fxbase_fixture.h"

namespace fxemitter {
using anires::U;
using anires::Check;

struct Data : fxbase::Record {
    explicit Data(U n) : Record{n} {}
    U Blueprint() const { return (i/2)%3; }
    int Pending() const { return int(i%39)-10; }
    int Type() const { return int(i%19)-5; }
    U FirstTick() const { return i*0xd461725du; }
    U Mask() const { return i*0x903ab08fu; }
    int Limit() const { return int(i%23)-2; }
    bool Visible() const { return (i&1)!=0; }
    bool Prepared() const { return (i&8)!=0; }
    bool Owned() const { return !Scripted(); }
    U Count(U curve) const { return (i+curve)%5; }
    fxbase::Record Bounds(U curve) const { return {i+17*curve}; }
    fxbase::Record Keys(U curve) const { return {i+41*curve}; }
    std::string Name() const { return "/emitter/"+std::to_string(i)+".dds"; }
    bool Textured() const { return i%4!=2; }
    int First() const { return -int(i); }
    int Second() const { return int(i*int(i)); }
    int Blend() const { return int(i%31); }
    int Z() const { return int(i%9); }
    bool Flag0() const { return i%3==0; }
    bool Flag1() const { return i%7!=0; }
};
} // namespace fxemitter
