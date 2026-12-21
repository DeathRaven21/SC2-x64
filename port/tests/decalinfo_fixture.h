#pragma once
#include "aniresource_fixture.h"
#include "decal_fixture.h"

namespace decalinfo {
using anires::U;
using anires::Check;

struct Data {
    U i;
    U Count() const { return i%9; }
    U Id(U j) const { return 0x80000001u+0x513ab877u*i+j; }
    decal::Input Value(U j) const {
        decal::trial=i;
        decal::tick=i*0x36f49d1u;
        decal::Input v(i+j);
        if ((i+j)%7==0) v.texture+=std::string("\0last",5);
        if (j%4==2) v.type.clear();
        if (j%5==0) v.secondary=std::string(i%47,'s');
        return v;
    }
};
} // namespace decalinfo
