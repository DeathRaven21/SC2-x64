#pragma once
#include "simarmy_fixture.h"

namespace brainperson {
using simarmy::Require;
using simarmy::U;

struct Sample {
    U i;
    U Mode() const { return i%8; }
    bool Present() const { return Mode()!=7; }
    bool Sim() const { return i&8; }
    float Value(U j) const { return float(int((i*0x7c11u+j*3577)%7223)-3611)*0.0625f; }
    U Size(U kind) const { return (i*13+kind*17)%11; }
    std::string Text(U kind,U j) const {
        return (i+kind+j)%7 ? simarmy::Name(i*7+kind*13+j):"";
    }
};
} // namespace brainperson