#pragma once
#include "rootplan_fixture.h"
#include "squadser_fixture.h"

namespace platoonser {
using simarmy::U;
using simarmy::Require;

struct Sample {
    U i;
    bool Army() const { return i%5<2; }
    bool Owned() const { return i%15==2; }
    U Count() const { return Army() ? i/2%4:1; }
    bool StageFirst() const { return (i/5)&1; }
    Sample Group(U k) const { return {i*3+29*k}; }
    std::string Text(U j) const { return (i+j)%7 ? simarmy::Name(i+83*j):""; }
    bool Flag(U j) const { return (i>>(j%5))&1; }
    U Value(U j) const { return 0xdee04243u*(i+j); }
    float Scale(U j) const { return float(int((i+j)%93)-42)*0.0625f; }
    U Movement() const { return i%8; }
    bool Item() const { return (i/3)&1; }
    bool Base() const { return (i/5)&2; }
    bool Root() const { return i%4!=0; }
};
} // namespace platoonser