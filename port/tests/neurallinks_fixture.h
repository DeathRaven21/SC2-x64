#pragma once
#include "simarmy_fixture.h"

namespace neurallinks {
using simarmy::Require;
using simarmy::U;
struct Sample {
    U i;
    U Count() const { return i%19; }
    U Size() const { return (i*37)%23; }
    std::string Key(U k) const {
        return k ? std::string(k*11%31,char('A'+k))+std::to_string(k):std::string{};
    }
    U Pick(U k) const { return (13*i+7*k)%3; }
};
} // namespace neurallinks