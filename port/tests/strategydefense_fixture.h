#pragma once
#include "strategymaps_fixture.h"

namespace strategydefense {
using simarmy::Require;
using simarmy::U;
struct Sample {
    U i;
    U Count() const { return (3*i)%18; }
    U Links() const { return (7*i)%19; }
    U Pick(U j) const { return (i+j+j/5)%3; }
    bool Occupied() const { return (i&1)!=0; }
    template<class T> T Position() const {
        return {float(i)*.0625f-35,float(i%9)-4,128.f-float(i)*.125f};
    }
    template<class T> T Slot(U j) const {
        return {int(i*37)-int(j*19),int(j*53)-int(i*7),0xffffffffu-i*13-j*7};
    }
    template<class T> void CheckSlot(T value,U j) const {
        auto ref=Slot<T>(j);
        Require(ref.jumps==value.jumps && ref.step==value.step && ref.index==value.index);
    }
    auto Counts(FILE* file=nullptr) const {
        if (file) std::rewind(file);
        auto counts=strategymaps::Sample{i}.Seed<strategymaps::Counts>(file,false);
        if (file) std::rewind(file);
        return counts;
    }
};
} // namespace strategydefense
