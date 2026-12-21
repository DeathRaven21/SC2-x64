#pragma once
#include "commandplan_fixture.h"
#include <vector>

namespace commandplan {
struct NeuralCase : Case {
    bool Air() const { return Kind()==0; }
    bool Land() const { return Kind()==1; }
    unsigned Level() const { return Version(Land()?5:4); }
    bool Present(unsigned v) const { return Level()>v+unsigned(Land()); }
    unsigned Layer() const { return 1u<<(i%5); }
    unsigned Bit(unsigned n) const { return (i+11*n)%31; }
    float Number(unsigned n) const { return Scalar()*.25f+float(n)*1.75f; }
    unsigned Points() const { return (i/3)%8; }
    std::vector<std::string> Strings() const {
        std::vector<std::string> values;
        for (unsigned k=0;k<(i/5)%5;++k) values.push_back(Id(k));
        return values;
    }
    std::vector<float> Samples(unsigned slot) const {
        std::vector<float> values;
        for (unsigned k=0;k<(i+slot)%11;++k) values.push_back(Number(k+17*slot));
        return values;
    }
};
} // namespace commandplan
