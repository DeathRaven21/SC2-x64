#include "platoon_order_host.h"
#include <stdexcept>
#include "neural_inputs_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/EntityScript.h"
#include "../src/moho/InfluenceMap.h"
#include "../src/moho/PlatoonNeuralInputs.h"
#include "../src/moho/WeaponBlueprint.h"

namespace forceTest {
using namespace aibrain64;
class Catalog final : public porder::Rules {
public:
    EntityCategory removed,upgrade,command;
    EntityCategory ParseCategory(const char* name) override {
        Check(!std::strcmp(name,exclude));
        return removed;
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        if (!std::strcmp(name,"COMMAND")) return command;
        Check(!std::strcmp(name,"UPGRADEMODULE"));
        return upgrade;
    }
};

struct Native : porder::Native {
    Scenario q;
    Catalog rules;
    STIMap terrain{128,128};
    CInfluenceMap influence;
    std::unique_ptr<RWeaponBlueprint> definitions[2*N];
    CAiAttackerImpl attacks[N];
    UnitSet group;
    explicit Native(Scenario scenario) : porder::Native(Trial{0}),q(scenario) {
        sim.mRules=&rules;sim.mMap=&terrain;sim.mArmies={nullptr,&game.enemy,&game.army};
        game.army.mVariable.mSets[2].Add(1);
        influence=CInfluenceMap(sim,game.army);
        game.army.mInfluenceMap=&influence;
        for (int i=0;i<16;++i)
            for (int j=0;j<10;++j) influence.mCells[i].mObserved[1].mValues[j]=q.Score(i,j);
        Run(game.vm,script);
        for (int j=0;j<N;++j) {
            if (q.Excluded(j)) rules.removed.mSet.Add(32+j);
            if (q.Upgrade(j)) rules.upgrade.mSet.Add(32+j);
            if (q.Commander(j)) rules.command.mSet.Add(32+j);
            auto& unit=units[j];
            auto& bp=*types[j];
            Check(unit.CScriptObject::Attach(Global(game.L,q.Script(j))));
            if (q.Member(j)) group.Insert(&unit);
            if (q.Mobile(j) && !motion[j]) motion[j]=std::make_unique<CUnitMotion>(unit);
            unit.mUnitMotion=q.Mobile(j)?motion[j].get():nullptr;
            unit.mVariable.mUnknown115=q.Dead(j);
            unit.mVariable.mUnknown1C[0]=q.Health(j);
            unit.mVariable.mUnknown64=q.Done(j);
            unit.mUnitVariable.mUnknown20=q.State(j)?(1<<14):0;
            unit.GetAttributes().mValues[14]=q.Build(j);
            unit.GetAttributes().mValues[16]=q.Repair(j);
            bp.mPhysics.mMaxSpeed=q.Speed(j);
            bp.mEconomy.mMassValue=q.Mass(j);bp.mEconomy.mEnergyValue=q.Energy(j);
            auto& attacker=attacks[j];
            attacker.mUnit=&unit;
            if (q.Armed(j)) unit.mAttacker=&attacker;
            for (int k=j*2;k<j*2+2;++k) {
                definitions[k]=std::make_unique<RWeaponBlueprint>("arm",&rules);
                definitions[k]->mProjectilesPerOnFire=q.Shots(k);
                auto& gun=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
                gun->mBlueprint=definitions[k].get();
                gun->mAttributes.mDamage=q.Damage(k);
                gun->mAttributes.mRateOfFire=q.Rate(k);
                gun->mAttributes.mMaxRadius=q.Radius(k);
                gun->mFlags7C=q.Flags(k);gun->mEnabled=q.Enabled(k);
            }
        }
    }
    ~Native() {
        for (auto& u:units) u.mAttacker=nullptr;
    }
    void Compare() {
        for (auto& unit:units) Value(Bits(GetShieldHealth(unit)));
        auto c=q.Center();
        gpg::Vector3 pos{c.x,c.y,c.z};
        std::vector<gpg::Vector3> points{{100,100,100},{20,20,20}};
        NeuralThreatPoint(points,platoon,pos,q.Range());
        Check(points.size()==1);
        for (auto f:{points[0].x,points[0].y,points[0].z}) Value(Bits(f));
        std::vector<float> own{1,2},other{3,4,5},input{6};
        for (int layer:layers) {
            NeuralForceStats(other,platoon,layer,16,q.Scale(),group);
            Check(other.size()==15);
            other.push_back(float(q.i%3));
            other.push_back(float(q.i%7));
            NeuralCombatInputs(input,own,platoon,ELayer(layer),pos,q.Range(),other,group);
            for (auto* data:{&other,&own,&input}) {
                Value(data->size());
                for (float value:*data) Value(Bits(value));
            }
        }
        if (!q.i) {
            other.resize(16);
            bool rejected=false;
            try { NeuralCombatInputs(input,own,platoon,LAYER_Air,pos,q.Range(),other,group); }
            catch (const std::invalid_argument&) { rejected=true; }
            Check(rejected);
        }
        Check(!lua_gettop(game.L));
    }
};
} // namespace forceTest
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return forceTest::Cases<forceTest::Native>(argc,argv);
}
