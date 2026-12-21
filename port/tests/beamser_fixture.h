#pragma once
#include "entityser_fixture.h"

namespace beamser {
using entityser::U;
using entityser::Scalar;
using entityser::Check;
struct Data {
    U i;
    int Version() const { return i%3==0?0:1; }
    U Id() const { return 0x50000000+i; }
    bool Listen() const { return i&1; }
    bool Effect() const { return i&2; }
    bool Weapon() const { return i&4; }
    bool Enabled() const { return i&8; }
    bool Monitor() const { return i&16; }
    int Number(U offset) const { return int(i*0x3745ba83u+offset*0x49dd852du); }
    void Lexical(const std::string& s) const {
        if (!Effect()) Check(s=="NULL");
        else Check(s.size()>2 && s.front()=='[' && s.back()==']' && s.find("IEffect")!=std::string::npos);
    }
};
} // namespace beamser
