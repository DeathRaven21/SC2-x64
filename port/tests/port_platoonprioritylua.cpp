#include "platoonlua_native.h"
#include "platoonprioritylua_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/PlatoonPriorityLua.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/WeaponBlueprint.h"

namespace platoonprioritylua {
using namespace Moho;
struct Data : aibrain64::Catalog {
    EntityCategory all;
    RUnitBlueprint bp[N]{{"a",this},{"b",this},{"c",this},{"d",this},{"e",this}};
    const EntityCategory& LookupCategory(const char* name) const override {
        aibrain64::Check(!std::strcmp(name,"ALLUNITS"));
        return all;
    }
};
struct Native : platoonlua64::World<PlatoonPriorityLuaBindings,N> {
    Data data;
    STIMap terrain{16,16};
    SpatialDB spatial{16,16};
    gpg::BitArray2D mask{16,16};
    BuildOccupancy space{terrain,mask,mask,&spatial};
    CAiReconDBImpl recon;
    ReconBlip visible;
    std::unique_ptr<SpatialEntry> entries[N];
    RWeaponBlueprint bp{"test",&data};
    CAiAttackerImpl attackers[2];
    Native() : World(init) {
        sim.mOccupancy=&space;
        sim.mRules=&data;
        game.army.mRecon=&recon;
        game.enemy.mConstant.mIndex=5;
        game.army.mVariable.mSets[2].Add(5);
        bp.mTargetPathType=PMT_Count;
        data.all.mHelper.mRules=&data;
        for (int i=0;i<N;++i) {
            auto& u=units[i];
            u.mArmy=&game.army;
            u.mSim=&sim;
            u.mConstant.mBlueprint=&data.bp[i];
            data.bp[i].mBlueprintOrdinal=32+i;
            if (i>=2) {
                entries[i]=std::make_unique<SpatialEntry>(spatial,0x100,&u);
                data.all.mSet.Add(32+i);
                continue;
            }
            auto& a=attackers[i];
            a.mUnit=&u;
            auto& w=a.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
            w->mBlueprint=&bp;
            p[0].Assign(u,SQUADCLASS_Attack);
        }
        aibrain64::PutCategory(game.L,data,"all",{34,35,36});
        aibrain64::PutCategory(game.L,data,"first",{34,36});
        aibrain64::PutCategory(game.L,data,"second",{35});
        aibrain64::PutCategory(game.L,data,"last",{36});
    }
    ~Native() { units[0].mAttacker=units[1].mAttacker=nullptr; }
    void Set(Scenario s) {
        recon.mBlips.clear();
        for (int i=0;i<2;++i) {
            auto& u=units[i];
            u.mAttacker=s.Attacker(i)?&attackers[i]:nullptr;
            attackers[i].mWeapons[0]->mFlags7C=s.Mask(i);
            u.mVariable.mUnknown115=s.Dead(i);
            u.mVariable.mUnknown114=s.Building(i);
        }
        for (int i=2;i<N;++i) {
            auto& u=units[i];
            u.mArmy=s.Own(i)?&game.army:&game.enemy;
            if (s.Visible(i)) recon.mBlips.emplace(u.GetId().value,&visible);
            u.mVariable.mLayer=ELayer(s.Layer(i));
            u.mVariable.mUnknown115=s.Dead(i);
            u.mVariable.mUnknown18=s.Flag(i)?2:0;
            u.mUnitVariable.mUnknown20=s.Attached(i)?1<<14:0;
            auto v=s.Position(i);
            u.mVariable.mTransform28.position={v.x,v.y,v.z};
            entries[i]->Update({{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}});
        }
    }
};
} // namespace platoonprioritylua
int main(int argc,char** argv) {
    return platoonprioritylua::RunTests<platoonprioritylua::Native>(argc,argv);
}
