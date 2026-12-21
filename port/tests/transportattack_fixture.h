#pragma once
#include "classic_platoon_fixture.h"

namespace classic {
struct LiftSearch {
    Scenario t;
    float Count() const {
        constexpr float values[]{0,1,1.5f,.99f,2,-1,0,5};
        return values[t.Row()%8];
    }
    bool HasStat() const { return t.Row()%8!=0; }
    bool Enemy() const { return t.Row()%4!=2; }
    Point Goal() const {
        if (t.Mode()==3 || t.Mode()==17) return t.Goal();
        auto p=attackPath::start;
        if (t.Mode()==0 || t.Mode()==16) return {};
        if (t.Mode()==2) p.x+=5.f;
        if (t.Mode()==6) p.x+=4.99f;
        return p;
    }
    Point EnemyStart() const { return t.Row()%2?attackPath::start:attackPath::goal; }
    int Phase() const { return t.Mode()==16 || t.Mode()==10 ? 1:t.Phase(); }
};
} // namespace classic
