#pragma once
#include "fxbase_fixture.h"

namespace fxring {
using anires::U;
using anires::Check;

enum Kind { Beam, Trail, Emitter };
struct Record {
    U i;
    U Count() const { return i%13; }
    fxbase::Record Row(U j) const { return {i*19+j}; }
    Kind Type(U j) const { return Kind((j+i/3)%3); }
    U Group(U j) const { return (i+j/2)%2; }
    bool Expired(U j) const { return i%11==3 || (i+j*7)%5==4; }
    std::string Name() const { return "mixed/texture-"+std::to_string(i); }
    U Uses(U group) const {
        U n=0;
        for (U j=0;j<Count();++j)
            if (!Expired(j) && Group(j)==group) n+=Type(j)==Trail ? 1:2;
        return n;
    }
};
} // namespace fxring
