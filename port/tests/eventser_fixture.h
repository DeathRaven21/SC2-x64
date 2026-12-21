#pragma once
#include "simarmy_fixture.h"
#include <map>
#include <vector>

namespace eventser {
using simarmy::U;
using simarmy::Require;
struct Plan {
    U i;
    U Mode() const { return i%8; }
    bool StageFirst() const { return (i&1)!=0; }
    bool Owned() const { return Mode()<2; }
    bool Existing() const { return Mode()>=6; }
    bool HasBrain() const { return i%11!=2; }
    U Delay() const { return 1+i%23; }
    U A() const { return i*3231+7; }
    U B() const { return ~A(); }
    U Period() const { return i%6==5?~i:100+i; }
    U Elapsed() const { return i%14==4?~i:i%37; }
    U Count() const { return i%5; }
    U Size(U j) const { return (i+3*j)%7; }
    U Index(U j,U k) const { return (i+5*j+9*k)%11; }
    U Repeat(U j,U k) const { return (i+5*j+k)%3; }
    bool Triggered(U j,U k) const { return ((i+j+k)&1)!=0; }
    int Hits(U j,U k=7) const { return 3*int(i)-27*int(j)-12*int(k); }
    bool Base(U j,U k) const { return (i+j+2*k)%4!=0; }
    bool Exhausted(U j) const { return (i+j)%3==0; }
    bool Blueprint(U j) const { return (i+3*j)%4!=1; }
    U Tag(U j,U k=7) const { return (i+j*13+k)*1234567u; }
    std::string Text(U j,U k) const { return simarmy::Name(i+3*j+5*k); }
    U Ordinal(U j,U k) const { return (i+7*j+31*k)%95; }
    U Cursor() const { return i%3; }
};
} // namespace eventser
