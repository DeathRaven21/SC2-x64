#pragma once
#include "platoon_order_fixture.h"

namespace pcapture {
using namespace porder;
template<class Driver> int Cases(int n) {
    for (int i=0;i<n;++i) {
        Trial q{i};
        Driver d(q);
        Value(i);
        d.Child(i%9?N-1:-1);
        d.Trace();
        if (i%13==4) d.Phase(3);
        d.Trace();
        d.Dead(i%2?N-1:0);
        d.Trace();
        d.Report();
        d.Close();
        std::puts("");
    }
    return 0;
}
} // namespace pcapture
