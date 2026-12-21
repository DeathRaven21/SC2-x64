#pragma once
#include "game_rules.h"

namespace weapon32 {
using namespace blueprint32;
constexpr U Descriptor=0x153a3dc;
constexpr U Size=0x3c0;

// Call after RBlueprint, RRuleGameRules, RResId, EPathMoveType, ELayer and
// vector<string> registration. The caller finishes via SER_RunHelpers.
inline void RegisterWeapon() {
    for (U fn=0x1069f00;fn<=0x1069fc0;fn+=32) Call(fn);
    Call(0x1069fe0);
    Call(0x106a010);
    Call(0x106a060);
}

struct Weapon {
    Blueprint bp;
    U data[(Size-sizeof(Blueprint))/4];
    void Init(Spec& spec,const std::string& name) {
        reftest::Text text;
        text.assign(name.data(),name.size());
        Check(Call(0x5a8050,{0,P(&text)},{P(this),P(&spec)})==P(this));
    }
    void Drop() { Call(0x5a8470,{0,P(this)},{0}); }
};
static_assert(sizeof(Weapon)==Size);
} // namespace weapon32
