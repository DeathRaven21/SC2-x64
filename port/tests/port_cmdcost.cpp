#include "cmdcost_fixture.h"
#include "../src/moho/CommandCosts.h"
#include "../src/moho/CUnitCommand.h"
#include "../src/moho/Unit.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"
#include "../src/moho/ArmyStats.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/SimEconomy.h"
#include "../src/moho/CAiBrain.h"

namespace cmdcost {
using namespace Moho;

struct Catalog final : ISpec {
    int ordinal=0;
    int NextBlueprintOrdinal() override { return ordinal++; }
    LuaObject GetBlueprint(lua_State*,int) override { return {}; }
};
struct Silo final : IAiSiloBuild {
    U mode=0;
    RWeaponBlueprint bp;
    explicit Silo(ISpec* spec) : bp("ammo",spec) {}
    int Ammo(int) override { std::abort(); }
    bool Full(int slot) override { Show(0xf00+slot);return mode==1; }
    const RWeaponBlueprint* WeaponBlueprint(int slot) override {
        Show(0xa00+slot);
        return mode==2?nullptr:&bp;
    }
};
struct Army final : SimArmy, ICommandSpending {
    Sim sim;
    CAiBrain brain;
    CArmyStats stats;
    CEconomy economy;
    Unit* owner=nullptr;
    Army() {
        sim.mArmies.push_back(this);
        economy.mSim=&sim;
        economy.mArmyIndex=0;
    }
    CArmyStats* GetStats() override { return &stats; }
    Sim* GetSim() const override { return const_cast<Sim*>(&sim); }
    CEconomy* GetEconomy() override { Show(0xe0);return &economy; }
    CAiBrain* GetBrain() const override { Show(0xb0);return const_cast<CAiBrain*>(&brain); }
    void Record(Unit& unit,const SEconValue& values) override {
        Check(owner==&unit);
        Show(0xc0);
        for (int i=0;i<3;++i) Show(Bits(values[i]));
    }
};
struct Generic final : REntityBlueprint {
    using REntityBlueprint::REntityBlueprint;
    gpg::RType* GetClass() const override { return gpg::RTYPE_Of<REntityBlueprint>(); }
    gpg::RRef GetDerivedObjectRef() override { return {this,GetClass()}; }
};
struct Native {
    Catalog spec;
    Army army;
    Silo silo{&spec};
    Unit unit;
    CUnitCommand cmd;
    RUnitBlueprint builder{"builder",&spec},target{"target",&spec};
    Generic generic{"entity",&spec};
    Native() {
        target.mBlueprintOrdinal=45;
        builder.mBuild.mExcludedBuildModifiers.mSet.Add(45);
        unit.mConstant.mBlueprint=&builder;
        unit.mArmy=&army;
        army.owner=&unit;
    }
    void Nulls() {
        Check(!CanAffordCommand(&unit,nullptr,1));
        Check(!CanAffordCommand(nullptr,&cmd,1));
        RefundCommand(&unit,nullptr);
        RefundCommand(nullptr,&cmd);
    }
    void Prepare(const Sample& s) {
        builder.mGeneral.mMoveEnergyCost=s.move;
        target.mBlueprintOrdinal=s.excluded?45:63;
        target.mEconomy.mEnergyValue=s.energy;
        target.mEconomy.mMassValue=s.mass;
        unit.GetAttributes().mValues[21]=s.energyScale;
        unit.GetAttributes().mValues[22]=s.massScale;
        unit.mUnitVariable.mFlags68[5]=s.blocked;
        unit.mSiloBuild=s.silo?&silo:nullptr;
        silo.mode=s.silo;
        silo.bp.mAmmo.mEnergyCost=s.energy;
        silo.bp.mAmmo.mMassCost=s.mass;
        army.economy.mTotals.mValues[0]={s.storedEnergy,s.storedMass,17.0f};
        army.brain.mCommandSpending=s.callback?&army:nullptr;
        cmd.mConstant.mBlueprint=s.target==2?static_cast<REntityBlueprint*>(&target):s.target?&generic:nullptr;
        cmd.mVariable.mType=EUnitCommandType(s.type);
        cmd.mVariable.mUnknown60=s.total;cmd.mVariable.mUnknown64=s.remaining;
        cmd.mVariable.mUnknown68=7.25f;cmd.mVariable.mUnknown6C=4.5f;
        cmd.mDirty=false;cmd.mUnknown14B=s.charged;
    }
    U Admit(int n) { return CanAffordCommand(&unit,&cmd,n); }
    void Pay(int n) { PayForCommand(unit,cmd,n); }
    void Refund() { RefundCommand(&unit,&cmd); }
    void Trace() {
        Show(Bits(cmd.mVariable.mUnknown68)); Show(Bits(cmd.mVariable.mUnknown6C));
        Show((U(cmd.mDirty)<<8)|(U(cmd.mUnknown14B)<<24));
        for (int i=0;i<3;++i) Show(Bits(army.economy.mTotals.mValues[0][i]));
        for (auto* key:keys) {
            auto* item=army.stats.GetItem(key,false);
            Show(item?U(item->mValue.load()):0);
        }
    }
};
} // namespace cmdcost

int main(int argc,char** argv) {
    Moho::UNIT_RegisterBlueprintReflection();
    gpg::SER_RunHelpers();
    gpg::RTYPE_Register(&typeid(cmdcost::Generic),gpg::RTYPE_Of<Moho::REntityBlueprint>());
    return cmdcost::Cases<cmdcost::Native>(argc>1?std::atoi(argv[1]):1024);
}
