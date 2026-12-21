#pragma once
#include <array>
#include <set>
#include <string>
#include <vector>

namespace Moho {
class Unit;
class REntityCostumeBlueprint;
class REntityCostumeSetBlueprint;
class REntityCostumeSetEntryBlueprint;

enum EUnitCostumeLayer : int { UCL_Default, UCL_Dynamic };

// Unit +0x840. A set entry resolves a costume only after all of its
// required and forbidden unit categories have been checked.
class UnitCostumes {
public:
    using Costume=REntityCostumeBlueprint;
    using Set=REntityCostumeSetBlueprint;
    explicit UnitCostumes(Unit& unit) : mUnit(unit) {}                         // 0x7af5f0

    void Initialize(const std::vector<std::string>& names,                   // 0x7af6d0
                    const std::vector<std::string>& categories);
    void Add(const Set&,EUnitCostumeLayer);                                    // 0x7afaa0
    void Remove(const Set&,EUnitCostumeLayer);                                 // 0x7afbc0
    void Clear(EUnitCostumeLayer layer) { mLayers.at(layer).clear(); }         // 0x7afc70
    bool HasCategory(const std::string&) const;                               // 0x7afcb0
    bool CanUse(const Set&) const;                                            // 0x7afcd0
    bool CanUse(const REntityCostumeSetEntryBlueprint&) const;                 // 0x7afff0
    EUnitCostumeLayer ActiveLayer() const {                                    // 0x7b0180
        return mLayers[UCL_Dynamic].empty()?UCL_Default:UCL_Dynamic;
    }
    Costume* FindDefault(const std::string&) const;                            // 0x7b0190
    bool Contains(Costume*,EUnitCostumeLayer) const;                           // 0x7b01d0
    bool Remove(Costume*,EUnitCostumeLayer);                                   // 0x7b0200
    Costume* MeshSource() const;                                              // 0x7b0250

    Unit& mUnit;
    std::array<std::vector<Costume*>,2> mLayers;
    std::set<std::string> mDefaultCategories,mCategories;
    std::vector<unsigned> mOrnaments;                                      // STI ornament handles
};
} // namespace Moho
