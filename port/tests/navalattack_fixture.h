#pragma once
#include "classic_platoon_fixture.h"

namespace classic {
struct SeaSearch {
    Scenario t;
    Point Goal() const {
        auto v=attackPath::start;
        if (t.Mode()==6) return t.Goal();
        if (t.Mode()==9) v.x+=t.Row()%2?49.99f:50.f;
        else if (t.Mode()==12) return {};
        else return attackPath::goal;
        return v;
    }
    Point Previous() const { return t.Row()%2 ? attackPath::start:Point{}; }
    bool Moving() const { return t.Moving() || t.Mode()==1 || t.Mode()==2; }
    int Phase() const {
        if (t.Mode()==6) return 0;
        if (t.Mode()==8 || t.Mode()==9 || t.Mode()==12 || t.Mode()==14) return 1;
        return t.Phase();
    }
    float CarrierTime() const { return t.Mode()==15 ? 3.f:t.Mode()==1 ? 2.99f:0.f; }
};
} // namespace classic
