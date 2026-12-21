#pragma once
#include "brainlists_fixture.h"
#include "brainperson_fixture.h"
#include "rootplan_fixture.h"

namespace brainser {
using simarmy::U;
using simarmy::Require;

struct Sample {
    U i;
    U Mode() const { return i%8; }
    int Version() const { return Mode()<3 ? 2:int(i/8%5)-1; }
    bool Preload() const { return Mode()>=2 && (i&16); }
    bool Profile() const { return i&4; }
    bool Simulation() const { return i%7!=3; }
    bool Army() const { return i%7!=0; }
    U Enemy() const { return i%3; }
    bool Stage(U k) const { return i%6==0 || (i>>(k+1))&1; }
    bool Task(U k) const { return ((i+2*k)%3)!=1; }
    bool Flag(U k) const { return ((i+k)%5)!=3; }
    U Size() const { return (i*13)%5; }
    U Cat(U k) const { return (i*317+k*197)%2460; }
    U Bits() const { return i%6; }
    std::string Key(U k) const { return simarmy::Name(i+k*7)+std::to_string(k); }
    std::string Plan() const { return i%3 ? simarmy::Name(i+6):""; }
    std::string Victory() const { return simarmy::Name(7*i+5); }
    std::string LoadedVictory() const { return Version()>0?Victory():Preload()?"keep":""; }
    rootplan::Sample TaskSample(U k) const { return {(i*19+k*31)|32u}; }
    brainlists::Sample Lists() const { return {i}; }
    brainperson::Sample Personality() const { return {i*7+5}; }
};
} // namespace brainser