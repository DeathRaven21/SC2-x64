#pragma once
#include "armser_fixture.h"
#include <string>

namespace aimser {
using actorser::U;
using actorser::Check;
using actorser::Emit;
struct Sample : armser::Sample {
    explicit Sample(actorser::Sample r) : armser::Sample(r) {}
    bool Weapon() const { return (k&1)!=0; }
    bool Blueprint() const { return (k&2)!=0; }
    bool Projectile() const { return (k&4)!=0; }
    bool Sentinel() const { return (k&8)!=0; }
    std::string Label() const {
        const unsigned lengths[]={0,1,15,16,31,72,111};
        return std::string(lengths[k%7],char('A'+k%26));
    }
    float Number(U i) const { return Angle(i+3,i%7); }
    int ResetTime() const { return int(k*12345)-99; }
    int ResetTimer() const { return -1234567+int(k); }
    void CheckLexical(const std::string& text) const {
        if (Weapon()) Check(text.size()>2 && text.front()=='[' && text.back()==']' &&
                           text.find("UnitWeapon")!=std::string::npos);
        else Check(text=="NULL");
    }
};
} // namespace aimser
