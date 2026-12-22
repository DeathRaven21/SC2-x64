#include "platoonlua_native.h"
#include "platoontargetlua_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/PlatoonTargetLua.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/WeaponBlueprint.h"

namespace platoontargetlua {
using namespace Moho;
struct Data : aibrain64::Catalog {
    EntityCategory mobile,building;
    RUnitBlueprint bp[N+1]{{"actor",this},{"a",this},{"b",this},{"c",this},{"d",this},{"base",this}};
    Data() {
        mobile.mHelper.mRules=building.mHelper.mRules=this;
        building.mSet.Add(32+N);
        for (int j=0;j<=N;++j) bp[j].mBlueprintOrdinal=32+j;
    }
    RBlueprint* AtOrdinal(int n) const override {
        return n>=32 && n<=32+N ? const_cast<RUnitBlueprint*>(bp+(n-32)):nullptr;
    }
    const EntityCategory& LookupCategory(const char* name) const override {
        if (!std::strcmp(name,"MOBILE")) return mobile;
        aibrain64::Check(!std::strcmp(name,"STRUCTURE"));
        return building;
    }
};
struct Native : platoonlua64::World<PlatoonTargetLuaBindings,N+1> {
    Data data;
    CAiReconDBImpl recon;
    ReconBlip blips[N];
    RWeaponBlueprint bp{"test",&data};
    CAiAttackerImpl attacker;
    Native() : World(init) {
        sim.mRules=&data;
        auto& army=game.army;
        army.mRecon=&recon;
        game.enemy.mConstant.mIndex=5;
        army.mVariable.mSets[2].Add(5);
        army.mFirstUnitOrdinal=army.mLastUnitOrdinal=32+N;
        army.mUnitSets.resize(1);
        army.mUnitSets[0].Insert(&units[N]);
        for (U j=0;j<=N;++j) {
            units[j].mConstant.mBlueprint=data.bp+j;
            units[j].mArmy=&army;
        }
        bp.mTargetPathType=PMT_Count;
        attacker.mUnit=units;
        auto& gun=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
        gun->mBlueprint=&bp;
        p[0].AddSquad(SQUADCLASS_Attack,"None");
        p[0].Assign(units[0],SQUADCLASS_Attack);
        aibrain64::PutCategory(game.L,data,"all",{33,34,35,36});
        aibrain64::PutCategory(game.L,data,"odd",{33,35});
    }
    ~Native() { units[0].mAttacker=nullptr; }
    void Set(Scene s) {
        auto position=[&](U j,Point v) {
            units[j].mVariable.mTransform28.position={v.x,v.y,v.z};
        };
        position(0,Actor(s));position(N,Base(s));
        units[0].mAttacker=s.Vehicle()?&attacker:nullptr;
        attacker.mWeapons[0]->mFlags7C=s.FireMask();
        recon.mOrdered.clear();
        for (U j=1;j<N;++j) {
            auto& u=units[j];
            u.mArmy=s.Own(j)?&game.army:&game.enemy;
            u.mVariable.mUnknown115=s.Dead(j);
            u.mUnitVariable.mUnknown20=U(s.Attached(j))<<14;
            u.mVariable.mLayer=ELayer(s.Layer(j));
            data.bp[j].mEconomy.mMassValue=s.Mass(j);
            data.bp[j].mEconomy.mEnergyValue=s.Energy(j);
            blips[j].mSource.Set(s.Remember(j)?&u:nullptr);
            recon.mOrdered.push_back(blips+s.First(j-1));
            position(j,s.Position(j));
        }
    }
};
} // namespace platoontargetlua

int main(int argc,char** argv) {
    return platoontargetlua::Cases<platoontargetlua::Native>(argc,argv);
}
