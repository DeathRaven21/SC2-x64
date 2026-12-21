#pragma once
#include "classic_platoon_fixture.h"

namespace classic {
struct AirSearch {
    Scenario t;
    int Phase() const {
        if (t.Current() || t.Mode()==4 || t.Mode()==7) return 1;
        return t.Phase();
    }
    float TargetTime() const { return t.Mode()==8 ? (t.Row()%2?10.f:10.1f):0.f; }
    float CarrierTime() const { return t.Mode()==15 ? 5.f:t.Mode()==1 ? 4.99f:0.f; }
    unsigned LastTick() const { return t.Row()%3==0 ? 3073:0; }
};
} // namespace classic
