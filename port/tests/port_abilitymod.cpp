#include "ability_runtime.h"

namespace modifiers {
struct Native {
    Army army;
    Unit unit;
    Catalog catalog;
    RAbilityBlueprint bp{"test",&catalog};
    std::unique_ptr<RAbilityBlueprint> entries[6];
    std::vector<AbilityEnableState> saved;
    RAbilityBlueprintAbilityStateEvent change;
    static void Init() { ECON_RegisterReflection();gpg::SER_RunHelpers(); }
    static void Finish() {}
    Native() {
        unit.mArmy=&army;unit.mSim=&army.sim;army.owner=&unit;
        // The original uses an unchecked enum value as a storage index.
        // Invalid values are exercised only on the guarded implementation.
        army.trace=false;
        for (const char* text:{"3","invalid-resource"}) {
            bool rejected=false;
            try { ApplyAbilityResources(unit,bp,{1,0,text,""}); }
            catch (const std::invalid_argument&) { rejected=true; }
            Check(rejected);
        }
        army.trace=true;
        for (U i=0;i<6;++i) {
            entries[i]=std::make_unique<RAbilityBlueprint>(keys[i],&catalog);
            entries[i]->mResourceId.mName=ids[i];
        }
    }
    void Prepare(const Sample& s) {
        bp.mActivationConditions.resize(s.require);
        if (s.require) bp.mActivationConditions[0].mConditionType=EAACT_Resource;
        auto& items=unit.mUnitVariable.mAbilities;
        items.resize(s.count);
        for (U j=0;j<s.count;++j) {
            items[j].mBlueprint=entries[j].get();
            items[j].mEnabled=(s.initial>>j)&1;
        }
        change.mEnable.assign(keys,keys+s.enables);
        change.mDisable.clear();
        for (U j=0;j<s.disables;++j) change.mDisable.emplace_back(keys[5-j]);
        for (U i=0;i<3;++i) {
            army.economy.mTotals.mValues[0][i]=s.stored[i];
            army.economy.mGiven[i]=s.given[i];
        }
        army.brain.mCommandSpending=s.record?&army:nullptr;
    }
    void Capture() {
        CaptureAbilityStates(unit,saved);
        Check(saved.size()==unit.mUnitVariable.mAbilities.size());
        for (U i=0;i<saved.size();++i) {
            Check(saved[i].mAbilityId==ids[i]);Show(saved[i].mEnabled);
        }
    }
    void State() { for (auto& x:unit.mUnitVariable.mAbilities) Show(x.mEnabled); }
    void Change() { ApplyAbilityStates(unit,change);State(); }
    void Restore() { RestoreAbilityStates(unit,saved);State(); }
    void Transfer(const Sample& s) {
        RAbilityBlueprintResourceEvent ev{s.sourceAmount,s.targetAmount,s.source,s.target};
        Show(ApplyAbilityResources(unit,bp,ev));
        for (U i=0;i<3;++i) {
            Show(Bits(army.economy.mTotals.mValues[0][i]));Show(Bits(army.economy.mGiven[i]));
        }
    }
    void Release() { saved.clear(); }
};
} // namespace modifiers

int main(int argc,char** argv) {
    return modifiers::Cases<modifiers::Native>(argc,argv);
}
