#pragma once
#include "aniresource_fixture.h"
#include <cstring>

namespace fxvectors {
using anires::U;
using anires::Check;

struct Data {
    U i;
    U Floats() const { return i%37; }
    U Textures() const { return (i*7)%11; }
    U Bits(U j) const {
        const U special[]{0,0x80000000,1,0x7f800000,0xff800000,0xff91786a,0x7fc27abc};
        return (i+j)%17<7 ? special[(i+j)%17]:(i+117)*0x8472533du-j*0x753dd52fu;
    }
    U Saved(U j) const {
        U bits=Bits(j);
        return (bits&0x7fffffffu)>0x7f800000u ? bits|0x400000u:bits;
    }
    U Id(U j) const { return (j+i)%4; }
    std::string Name(U group) const {
        // Two different textures can have the same name.
        return group==3 ? "fx/"+std::to_string(i):"fx/long-archive-name-"+std::to_string(i);
    }
    U Uses(U group) const {
        U n=0;
        for (U j=0;j<Textures();++j) n+=Id(j)==group;
        return n;
    }
};
} // namespace fxvectors
