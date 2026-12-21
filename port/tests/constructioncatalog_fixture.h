#pragma once
#include "commanddata_fixture.h"

namespace worldselect {
constexpr const char* trayRecords=R"lua(
RegisterUnitBlueprint{BlueprintId='constructor',Categories={'ENGINEER','MOBILE','UIBASICSORTCATEGORY'}}
RegisterUnitBlueprint{BlueprintId='tankfactory',Categories={'FACTORY','STRUCTURE','UIBASICSORTCATEGORY'}}
RegisterUnitBlueprint{BlueprintId='module',Categories={'UPGRADEMODULE','UIADVANCEDSORTCATEGORY','INSIGNIFICANTUNIT'}}
RegisterUnitBlueprint{BlueprintId='experiment',Categories={'FACTORY','EXPERIMENTAL','EXPERIMENTALFACTORY','STRUCTURE'}}
RegisterUnitBlueprint{BlueprintId='science',Categories={'FACTORY','RESEARCHSTATION','UIBASICSORTCATEGORY'}}
RegisterUnitBlueprint{BlueprintId='transport',Categories={'TRANSPORTATION','MOBILE','UIADVANCEDSORTCATEGORY'}}
RegisterUnitBlueprint{BlueprintId='carrier',Categories={'PARALLELBUILDER','TRANSPORTATION','MOBILE'}}
RegisterUnitBlueprint{BlueprintId='builder',Categories={'PARALLELBUILDER','STRUCTURE','FACTORY','UIBASICSORTCATEGORY','UIADVANCEDSORTCATEGORY'}}
)lua";

inline U Priority(U n,U i) {
    const U values[]{0u,~0u,17u,42u,0x80000000u,17u,0x7fffffffu,4u};
    return values[(n+i)%8];
}
inline U Sequence(U n,U i) { return (i*i/2+i*5+n)%8; }
} // namespace worldselect
