#include "platoon_order_host.h"
#include "platoon_target_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/WeaponBlueprint.h"

namespace ptarget {
using namespace Moho;
struct Driver : Native {
    SpatialDB db{16,16};
    gpg::BitArray2D mask{16,16};
    BuildOccupancy space{terrain,mask,mask,&db};
    CAiReconDBImpl recon;
    ReconBlip visible;
    std::unique_ptr<SpatialEntry> entries[N];
    RWeaponBlueprint bp{"test",&catalog};
    CAiAttackerImpl attackers[2];
    explicit Driver(Scenario s) : Native(Trial{0}) {
        sim.mOccupancy=&space;
        game.army.mRecon=&recon;
        game.enemy.mConstant.mIndex=35;
        game.army.mVariable.mSets[2].Add(35);
        bp.mTargetPathType=PMT_Count;
        for (int i=0;i<2;++i) {
            auto& unit=units[i];
            auto& a=attackers[i];
            a.mUnit=&unit;
            auto* weapon=a.mWeapons.emplace_back(std::make_unique<UnitWeapon>()).get();
            weapon->mBlueprint=&bp;
            weapon->mFlags7C=s.Mask(i);
            if (s.Attacker(i)) unit.mAttacker=&a;
            unit.mVariable.mUnknown115=s.Dead(i);
            unit.mVariable.mUnknown114=s.Building(i);
            platoon.Assign(unit,SQUADCLASS_Attack);
        }
        for (int i=2;i<N;++i) {
            auto& u=units[i];
            if (!s.Own(i)) u.mArmy=&game.enemy;
            if (s.All(i)) catalog.empty.mSet.Add(32+i);
            if (s.Visible(i)) recon.mBlips.emplace(1+i,&visible);
            u.mVariable.mLayer=ELayer(s.Layer(i));
            u.mVariable.mUnknown115=s.Dead(i);
            u.mVariable.mUnknown18=s.Flag(i)?2:0;
            u.mUnitVariable.mUnknown20=s.Attached(i)?1<<14:0;
            auto v=s.Position(i);
            u.mVariable.mTransform28.position={v.x,v.y,v.z};
            entries[i]=std::make_unique<SpatialEntry>(db,0x100,&u);
            entries[i]->Update({{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}});
        }
        auto& priorities=platoon.GetSquad(SQUADCLASS_Attack)->mTargetPriorities;
        priorities.resize(s.Priorities());
        for (int k=0;k<s.Priorities();++k) for (int i=2;i<N;++i)
            if (s.InTier(k,i)) priorities[k].mSet.Add(32+i);
    }
    void CanAttack(int i) {
        Value(platoon.GetSquad(SQUADCLASS_Attack)->CanAttack(units[i]));
    }
    void Find(U kind,U side,bool gate,Point p,float radius) {
        auto* u=platoon.FindTarget(ESquadClass(kind),EAlliance(side),gate,{p.x,p.y,p.z},radius);
        Value(u?u->mConstant.mEntity.value:0);
    }
};
} // namespace ptarget
int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return ptarget::Cases<ptarget::Driver>(argc>1?std::atoi(argv[1]):512);
}
