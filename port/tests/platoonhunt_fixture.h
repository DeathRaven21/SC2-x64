#pragma once
#include "classic_platoon_fixture.h"

namespace classic {
struct Search {
    Scenario t;
    int Phase() const { return t.Mode()==5?2:t.Mode()==15?3:t.Mode()==10?1:t.Mode()%2; }
    Point Goal() const {
        auto v=attackPath::start;
        if (t.Mode()==3) return {};
        if (t.Mode()==7) v.x+=5.f;
        if (t.Mode()==9) v.x+=4.99f;
        return v;
    }
    Point Enemy() const { return t.Row()%3==2 ? Point{30.875f,0,84.25f}:Goal(); }
    Point Contact() const { return {20.f,1.75f,13.f}; }
    bool Hidden() const { return t.Row()%4==1; }
    bool Moving() const { return t.Mode()==3 || t.Mode()==7 || t.Mode()==9 || t.Mode()==11; }
    unsigned Count() const { return t.Row()%8; }
    Point Candidate(unsigned j) const {
        if (j==0 && t.Row()%5==0) return Goal();
        if (j==0 && t.Row()%5==1) return {60.f,2,11.f};
        if (j==1) return {62.f,9,11.f};
        if (j==2) return {63.f,6,11.f};
        return {100.f-5*j,float(j),15.25f+j};
    }
    bool Out(unsigned j) const { return !t.Sea() && j==1 && t.Row()%3==0; }
};
template<class Driver> int Hunts(int n) {
    for (int i=0;i<n;++i) {
        Value(i);
        Driver d(Scenario{i/2,unsigned(i%2)});
        for (int j=0;j<5;++j) d.Step();
        d.Finish();
        std::puts("");
    }
    return 0;
}
} // namespace classic
