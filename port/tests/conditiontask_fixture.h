#pragma once
#include "conditionitem_fixture.h"

namespace conditiontask {
using conditionitem::Entry;
using simarmy::Require;
using simarmy::U;
struct Sample {
    U i;
    U Mode() const { return i%8; }
    U Count() const { return 2+i%7; }
    U Prefix() const { return Mode()>=4 && (i&16); }
    bool Wait() const { return i&8; }
    bool HasNull() const { return i&32; }
    U Delay() const { return i%4; }
    U Period() const { return 1+i%5; }
    U First() const { return (i/9)%(Count()+2); }
    U Query() const { return (i/13)%(Count()+3); }
    Entry Rule(U n) const { return {69*(i%41)+n%4}; }
    float Energy() const { return float(Rule(0).i)/8+(float(int(i%9)-3)/8); }
    float Mass() const { return float(Rule(0).i)/8+(float(int(i%5)-2)/8); }
};
} // namespace conditiontask
