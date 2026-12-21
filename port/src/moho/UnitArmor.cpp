#include "UnitArmor.h"
#include "ArmorDefinition.h"
#include "Unit.h"
#include "UnitBlueprint.h"
#include "UnitLifecycle.h"
#include "gpg/Decimal.h"
#include "gpg/Str.h"

namespace Moho {
void ApplyUnitArmor(Unit& unit) {
    auto* blueprint=unit.GetUnitBlueprint();
    if (!blueprint) return;
    const auto modifiers=ArmorDefinition(unit.GetLuaObject().State(),
                                         blueprint->mDefense.mArmorType.c_str());
    for (auto& item:modifiers) {
        const char* cursor=item.c_str();
        std::string name;
        // Only a space separates the damage type from the numeric suffix.
        if (gpg::STR_GetToken(&cursor," ",&name))
            unit.EnsureLifecycle().mArmor[name]=static_cast<float>(gpg::STR_Atof(cursor));
    }
}
} // namespace Moho
