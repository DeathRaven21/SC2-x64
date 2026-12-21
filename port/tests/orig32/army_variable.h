#pragma once
#include "army_ability.h"
#include "army_constant.h"
#include "economy.h"
#include "entity_category.h"

namespace army32 {
// Caller has installed the builtins, blueprint rules and RAbilityBlueprint.
// RegisterCategory also installs BVIntSet and its word vector.
inline void RegisterVariables() {
    category32::RegisterCategory();
    econ32::Register();
    RegisterAbilities();
    RegisterConstants();
    for (auto f:{0x1066f80,0x1066fa0,0x106b0c0,0x106b0e0,0x106b120,0x106b140}) Call(f);
}

struct alignas(8) Variable {
    U words[120];
    void Init() { Call(0x81dc10,{},{P(this)}); }
    void Destroy() { Call(0x621560,{P(this)}); }
    void Flag(U offset,bool value) { reinterpret_cast<unsigned char*>(words)[offset]=value; }
    bool Flag(U offset) const { return reinterpret_cast<const unsigned char*>(words)[offset]!=0; }
    void Add(U offset,U id) {
        U slot[3]{};
        Call(0x404650,{0,0,0,0,id,P(slot)},{P(this)+offset});
    }
    void SetName(const std::string& text) {
        Call(0x405770,{0,P(this)+0xec},{P(text.data()),U(text.size())});
    }
    void SetCount(U count) {
        auto t=bvser32::Lookup(0x153cc7c);
        auto idx=Call(bvser32::Slot(t,6),{0,t});
        Call(bvser32::Slot(idx,2),{0,idx},{P(this)+0x190,count});
    }
    AbilityInfo& Ability(U i) { return reinterpret_cast<AbilityInfo*>(words[0x190/4])[i]; }
};
static_assert(sizeof(Variable)==0x1e0);

struct Army {
    U constants[32]{};
    Variable variable{};
    Army() { Call(0x81de10,{},{P(this)}); }
    ~Army() {
        variable.Destroy();
        Call(0x81d960,{},{P(constants)});
    }
    Army(const Army&)=delete;
};
static_assert(sizeof(Army)==0x260);
} // namespace army32
