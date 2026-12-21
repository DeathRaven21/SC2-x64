#include "ability_runtime.h"
#include "ability_weapon_fixture.h"
#include "weapon_script.h"
#include "../src/moho/AbilityWeapons.h"
#include "../src/moho/AiAttacker.h"
#include "../src/moho/WeaponBlueprint.h"

namespace abilitywpn {
using namespace Moho;
struct Slot : weaponvm::Script {
    modifiers::Catalog catalog;
    RWeaponBlueprint bp{"test",&catalog};
    Slot() : Script(firetask::setup) { weapon.mBlueprint=weapon.mAttributes.mBlueprint=&bp; }
};
struct Native : IAiAttacker {
    Unit unit;
    Slot slots[4];
    U count=0;
    RAbilityBlueprintWeaponEvent change;
    std::vector<AbilityTaskWeaponState> saved;
    void SetDesiredTarget(const SCommandTarget&) override { std::abort(); }
    unsigned WeaponCount() const override { Show(0xc0+count);return count; }
    UnitWeapon* WeaponAt(unsigned i) const override {
        Show(0xa0+i);Check(i<count);return const_cast<UnitWeapon*>(&slots[i].weapon);
    }
    UnitWeapon* WeaponByLabel(const std::string& id) const override {
        std::printf("<%s>",id.c_str());
        for (U j=0;j<count;++j)
            if (slots[j].bp.mLabel==id) return const_cast<UnitWeapon*>(&slots[j].weapon);
        return nullptr;
    }
    void SetTargetTaskWaiting(UnitWeapon& weapon,bool waiting) override {
        for (U j=0;j<count;++j) if (&slots[j].weapon==&weapon) {
            Show((waiting?0xd0:0xe0)+j);return;
        }
        Check(false);
    }
    Native() {
        unit.mAttacker=this;
        for (U j=0;j<4;++j) {
            slots[j].bp.mLabel=labels[j];slots[j].weapon.mUnit=&unit;slots[j].weapon.mAttacker=this;
        }
    }
    void Prepare(const Sample& s) {
        count=s.count;unit.mUnknown9B2=false;
        for (U j=0;j<4;++j) {
            slots[j].weapon.mEnabled=(s.mask>>j)&1;
            slots[j].bp.mManualFire=(s.manual>>j)&1;
        }
        change.mToggleType=EAbilityWeaponToggleType(s.toggle);
        change.mEnable.assign(order,order+s.enables);
        change.mDisable.clear();
        for (U j=0;j<s.disables;++j) change.mDisable.emplace_back(order[5-j]);
    }
    void Capture() {
        CaptureAbilityWeapons(unit,saved);
        Check(saved.size()==count);
        for (U j=0;j<count;++j) { Check(saved[j].mLabel==labels[j]);Show(saved[j].mEnabled); }
    }
    void Change() { ApplyAbilityWeapons(unit,change); }
    void Restore(U n) {
        count=n;RestoreAbilityWeapons(unit,saved);
        if (saved.size()!=4) return;
        saved.reserve(9);
        auto it=saved.erase(saved.begin()+1);
        Check(it==saved.begin()+1 && it->mLabel==labels[2] && saved.size()==3);
    }
    void State() {
        Show(unit.mUnknown9B2);unit.mUnknown9B2=false;
        for (auto& slot:slots) { Show(slot.weapon.mEnabled);slot.Events(); }
    }
};
} // namespace abilitywpn
int main(int argc,char** argv) {
    return abilitywpn::Cases<abilitywpn::Native>(argc,argv);
}
