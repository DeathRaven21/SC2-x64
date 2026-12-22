#pragma once
#include "strategypoints_fixture.h"
#include "strategymaps_fixture.h"

namespace strategyser {
using simarmy::U;
using simarmy::Require;
struct Hint {
    U key,before;
    std::string Name() const {
        return std::string(1,char('A'+key))+(key%2 ? std::string(19,'x'):std::string("\0b",2));
    }
};
inline constexpr Hint inserts[]{
    {5,0},{2,5},{9,0},{4,5},{6,5},{8,2},{3,4},{7,2},{5,9},{2,0}
};
struct Plan {
    U i;
    U Mode() const { return i%10; }
    U Version() const { return Mode()<4 ? 2 : (i/2)%3; }
    bool StageFirst() const { return i&1; }
    bool Owned() const { return Mode()<2; }
    bool HasPlan() const { return i%11!=1; }
    bool Cells() const { return i%5!=3; }
    bool Events() const { return i%4!=0; }
    bool Team() const { return i%7!=0; }
    int Delay() const { return 1+int(i%51); }
    int Countdown(U j) const { return int(i)*3-int(j)*19; }
    bool Flag(U n) const { return (i>>n)&1; }
    U NumBases() const { return (i/3)%6; }
    U NumPoints() const { return (i/5)%4; }
    U Expansions() const { return i%2 ? ~i:i*123456; }
    std::string Name(U j) const { return simarmy::Name(i+j*5); }
    strategypoints::Sample Points() const { return {i}; }
    strategymaps::Sample Maps() const { return {i}; }
    template<class T> T Position(U j) const {
        return {Points().Value(j,1),Points().Value(j,3),Points().Value(j,5)};
    }
    template<class T> void CheckPos(const T& point,U j) const {
        auto v=Position<T>(j);
        Require(point.x==v.x && point.y==v.y && point.z==v.z);
    }
};
} // namespace strategyser
