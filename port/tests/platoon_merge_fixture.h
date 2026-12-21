#pragma once
#include "cmdr_fixture.h"

namespace mergeTest {
using namespace porder;
struct Data {
    U n;
    bool Disabled(U id) const { return (n+id*3)%11==0; }
    U Difficulty(U id) const { return (n/4+id*3)%7; }
    bool Enabled(U i) const { return (n+11*i)%5!=0; }
    U Plan(U i) const { return 21+(i+n/7)%3; }
    bool Reverse() const { return n%2; }
    U Leader() const { return n%3; }
    Point Position(U i) const { return {float(i*6-3),float(i*50),float((i%2)*4)}; }
};
template<class Driver> int Cases(int n) {
    for (int i=0;i<n;++i) {
        Driver test{Data{U(i)}};
        for (float r:{0.f,5.f,12.f,50.f}) for (U plan:{21,22,23}) {
            test.Query({0,3,0},r,plan);
            test.Query({15,0,4},r,plan);
        }
        std::puts("");
        test.Close();
    }
    return 0;
}
} // namespace mergeTest
