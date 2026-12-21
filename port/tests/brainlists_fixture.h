#pragma once
#include "simarmy_fixture.h"

namespace brainlists {
using simarmy::U;
using simarmy::Require;

struct Sample {
    U i;
    U Points() const { return (i*7)%26; }
    U Sites() const { return (i*5)%17; }
    float Axis(U k,U axis) const {
        return float(int((i*131+k*29+axis*43)%4029)-2014)*0.03125f;
    }
    int X(U k) const { return int(k/3)-4; }
    int Y(U k) const { return int(k%3)*83-int(i); }
    U Unit(U k) const { return (i+k)%5; }
    U Command(U k) const { return (i+2*k)%3; }
};
} // namespace brainlists