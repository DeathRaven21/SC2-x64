#include "../src/moho/AbilityBlueprint.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/HudCommandCost.h"
#include "../src/moho/UnitEnums.h"
#include "commandfunds_fixture.h"

namespace commandfunds {
using namespace Moho;
struct TestSpec:ISpec {
    int next=0;
    int NextBlueprintOrdinal() override { return next++; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Player {
    TestSpec spec;
    RAbilityBlueprint ability{"test",&spec};
    RUnitBlueprint unit{"test",&spec};
    RWeaponBlueprint weapons[4]{{"",&spec},{"",&spec},{"",&spec},{"",&spec}};
    bool CanPay(const Frame& f,bool empty,bool& known,float& mass,float& energy) {
        ability.mResource.mOnActivate.mSourceType=f.resource;
        ability.mResource.mOnActivate.mSourceAmount=f.amount;
        unit.mGeneral.mMoveEnergyCost=f.move;
        unit.mResolvedWeapons.clear();
        for (unsigned i=0;i<f.numWeapons;++i) {
            const auto& w=f.weapons[i];
            auto& target=weapons[i];
            target.mNukeWeapon=w.nuke;
            target.mAntiNukeWeapon=w.anti;
            target.mAmmo.mEnergyCost=w.energy;
            target.mAmmo.mMassCost=w.mass;
            unit.mResolvedWeapons.push_back(&target);
        }
        known=ui::HudCommandCost::Quote(f.name,f.ability<0?nullptr:&ability,&unit,empty?0:f.count,
                                         mass,energy);
        SEconValue balance{f.energy,f.mass,0};
        return ui::HudCommandCost::Affordable(f.name,f.ability<0?nullptr:&ability,&unit,f.count,
                                               f.focus>1?&balance:nullptr);
    }
};
} // namespace commandfunds
int main(int argc,char** argv) {
    Moho::UNIT_RegisterEnums();
    return commandfunds::Run<commandfunds::Player>(argc>1?std::atoi(argv[1]):4096);
}
