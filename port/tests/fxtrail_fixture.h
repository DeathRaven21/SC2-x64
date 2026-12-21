#pragma once
#include "fxbase_fixture.h"

namespace fxtrail {
using anires::U;
using anires::Check;

struct Data : fxbase::Record {
    explicit Data(U n) : Record{n} {}
    U Blueprint() const { return (i/2)%3; }
    int Pending() const { return int(i%53)-3; }
    U FirstTick() const { return i*0xd461725du; }
    bool Visible() const { return (i&1)!=0; }
    bool Direction() const { return (i&4)!=0; }
    bool Owned() const { return !Scripted(); }
};
} // namespace fxtrail
