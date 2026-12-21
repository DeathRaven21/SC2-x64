#pragma once
#include "BuildOccupancy.h"
#include "UnitBlueprint.h"
#include "gpg/RPointerType.h"
#include <map>

namespace gpg {
template<> inline constexpr const char* PointerDescriptor<Moho::RUnitBlueprint> = ".PAVRUnitBlueprint@Moho@@";
} // namespace gpg

namespace Moho {
// Stored pointers are borrowed from the rules catalog. The archive uses its
// own pointer tracking so repeated sites can name the same blueprint.
using BuilderSiteMap=std::map<unsigned,const RUnitBlueprint*>;

struct BuilderSites {
    BuilderSiteMap mEntries;                                                  // CAiBuilderImpl+0x18
    void Set(SOCellPos,const RUnitBlueprint*);                                 // 0x658000
    void Remove(SOCellPos);                                                    // 0x658030
    void Clear() { mEntries.clear(); }                                        // 0x658080
    const RUnitBlueprint* Nearest(SOCellPos& result,const BuildOccupancy&,
                                  const gpg::Vector3& position) const;         // 0x6580b0
};

void BUILDER_RegisterSites();                                                  // 0x106da80
} // namespace Moho
