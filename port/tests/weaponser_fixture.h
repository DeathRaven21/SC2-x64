#pragma once
#include "cmdactionser_fixture.h"
#include <string>

namespace weaponser {
using anires::Check;
using anires::U;
constexpr U modeCount=7;
struct Sample {
    U n,mode,target,policy,priorities,black;
    int slot,bone,misses;
    U counter;
    float speed,randomness,damage;
    std::string label;
    explicit Sample(U index) : n(index),mode(n%modeCount),target(n%3),policy(n%128),
        priorities((n/7)%5),black((n/17)%6),slot(int(n%7)-1),bone(int(n%19)-1),
        misses(int(n%13)-4),counter(0x9e3779b9u*n),speed((n&4)?-.0f:n*.25f),
        randomness((n&8)?-.0f:-.03125f*n),damage(1.125f*n),
        label(n%4==0?"":n%4==1?"turret":n%4==2?"a rather long aim bone name":std::string("aim\0here",8)) {}
    bool Has(U bit) const { return (n&(1u<<bit))!=0; }
    bool Dynamic() const { return mode>=5; }
    int Ticks() const { return int(n%47)-2; }
};
} // namespace weaponser
