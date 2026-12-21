#pragma once
#include <array>
#include <map>
#include <string>

namespace Moho {
class Unit;
class RAnimPackBlueprint;
class RRawAnimBlueprint;
class RRuleGameRules;
class CMersenneTwister;

struct UnitAnimationSlot {
    enum Kind { Empty,Pack,Raw } mKind=Empty;
    RAnimPackBlueprint* mPack=nullptr;
    RRawAnimBlueprint* mRaw=nullptr;
};

class UnitAnimationMap {
public:
    using Layers=std::array<UnitAnimationSlot,2>;
    explicit UnitAnimationMap(Unit* owner=nullptr) : mOwner(owner) {}             // 0x71c610
    void Declare(const std::string& name);                                    // 0x71c670
    void Bind(const std::string&,const std::string& asset,unsigned layer,
              RRuleGameRules&);                                               // 0x71c6e0
    void Clear(unsigned layer);                                                // 0x71c820
    void Clear(const std::string&,unsigned layer);                             // 0x71c870
    RRawAnimBlueprint* Select(const std::string&,CMersenneTwister*) const;     // 0x71c8c0
    Layers* Find(const std::string&);                                          // 0x71c8f0
    const Layers* Find(const std::string&) const;                              // 0x71c910

    std::map<std::string,Layers> mEntries;
    Unit* mOwner;
};
} // namespace Moho
