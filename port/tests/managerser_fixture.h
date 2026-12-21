#pragma once
#include "strategyitem_fixture.h"

namespace managerser {
using simarmy::U;
using simarmy::Require;
struct Case {
    U i;
    U Kind() const { return i%3+1; }
    U Mode() const { return (i/3)%8; }
    bool Owned() const { return Mode()<2; }
    bool BaseOnly() const { return Mode()==7; }
    bool Prefix() const { return !Owned() && (i/24)%2; }
    bool Brain() const { return i%5!=0; }
    bool Enabled() const { return i&1; }
    bool Sort() const { return i&4; }
    bool Extra() const { return i&8; }
    U Period() const { return i%4==2?0xfffffffd:i%13; }
    U Next() const { return i*173u+8192u; }
    U Count() const { return (i*3+1)%8; }
    bool IsNull(U n) const { return n==1 && i%5!=0; }
    strategyitem::Plan Plan(U n) const { return {i+n*29}; }
    std::string Base() const { return (Count()?simarmy::Name(i):std::string(118,'u'))+std::string("\0test",5); }
    int Engineers() const { return int(i%33)-16; }
    float Form(U j) const { return float(i+j*5)*0.5f-163.125f; }
    U Units() const { return (i/3)%9; }
};
} // namespace managerser