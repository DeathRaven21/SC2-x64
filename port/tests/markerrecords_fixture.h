#pragma once
#include "aniresource_fixture.h"

namespace markerrecords {
using anires::U;
using anires::Check;

struct Data {
    U i;
    U Count() const { return i%7; }
    int Key(U j) const { return int(13*j)-int(i%29); }
    U Size(U j) const { return i%19==0 ? 39 : (i*3+j)%5; }
    struct Entry {
        std::string name;
        float x,y,z;
    };
    Entry Value(U j,U k) const {
        std::string name=std::string((i+5*k+j)%38,'X');
        if (k%3==1) name+=std::string("\0node",5);
        return {name,float(Key(j)),float(k*7)*.125f,float(i%1003)*-.5f};
    }
};
} // namespace markerrecords
