#pragma once
#include "commandplan_fixture.h"
#include <vector>

namespace commandplan {
inline float Number(Case d,U k) { return d.Scalar()+(k+1)*3.125f; }

inline std::vector<std::string> Names(Case d) {
    std::vector<std::string> result;
    for (U i=0;i<d.i/2%7;++i) result.push_back(d.Id(i));
    return result;
}
} // namespace commandplan
