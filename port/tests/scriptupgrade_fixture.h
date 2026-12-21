#pragma once
#include "freshproduction_fixture.h"
#include <cstring>

namespace scriptupgrade {
using namespace freshproduction;
constexpr U slots=6;
inline U Bits(float f) { U u;std::memcpy(&u,&f,4);return u; }

struct Trial : Plan {
    U n;
    explicit Trial(U i):Plan(i,false,nullptr),n(i) {
        callbacks+=R"(
units={}
function unit:OnCreate() table.insert(units,self) end
function unit:OnHealthChanged(a,b) result=result..'H'..a..','..b end
function unit:OnStartRepeatQueue() result=result..'+' end
function unit:OnStopRepeatQueue() result=result..'-' end
)";
    }
    U Blueprint(U j) const { return j<2 && (n&64) ? 0:1; }
    U Guard(U j) const {
        if (j<2) return (n&(4u<<j)) ? j+2:slots;
        return (n>>(j-2))&1 ? 0:slots;
    }
    U Escort(U j) const {
        if (j<2) return (n&(8u<<j)) ? 5-j:slots;
        return (n>>(j-1))&1 ? 0:slots;
    }
    float Position(U j) const { return (int(n)*7-119+int(j)*13)*.0625f; }
    float Health() const { return float(n%169)*.625f; }
    float Maximum() const { return float(51+n%83)*1.75f; }
    bool Visible() const { return !(n&32); }
};
constexpr const char* notify="assert(select('#',NotifyUpgrade(units[1],units[2]))==0)";
} // namespace scriptupgrade
