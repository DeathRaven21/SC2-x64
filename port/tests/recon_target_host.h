#pragma once
#include "cmdr_native.h"
#include "recon_target_fixture.h"
#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/PlatoonTarget.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/WeaponBlueprint.h"

namespace reconTarget {
struct Native : cmdr::Native {
    SpatialDB db{16,16};
    gpg::BitArray2D mask{16,16};
    BuildOccupancy space{terrain,mask,mask,&db};
    CAiReconDBImpl recon;
    ReconBlip blips[N];
    std::unique_ptr<SpatialEntry> entries[N];
    RWeaponBlueprint bp{"test",&catalog};
    CAiAttackerImpl attacker;
    EntityCategory category;
    explicit Native(Scene s) : cmdr::Native(cmdr::Scenario{4}) {
        sim.mOccupancy=&space;
        game.army.mRecon=&recon;
        game.enemy.mConstant.mIndex=35;
        game.army.mVariable.mSets[2].Add(35);
        bp.mTargetPathType=PMT_Count;
        attacker.mUnit=&actor;
        auto& gun=attacker.mWeapons.emplace_back(std::make_unique<UnitWeapon>());
        gun->mBlueprint=&bp;gun->mFlags7C=s.FireMask();
        if (s.Vehicle()) actor.mAttacker=&attacker;
        platoon.mSquads[0]->mClass=SQUADCLASS_Attack;
        for (int i=1;i<N;++i) {
            auto& u=units[i];
            if (!s.Own(i)) u.mArmy=&game.enemy;
            if (s.Included(i)) category.mSet.Add(32+i);
            if (s.Visible(i)) recon.mBlips.emplace(i+1,&blips[i]);
            if (s.Remember(i)) blips[i].mSource.Set(&u);
            u.mVariable.mLayer=ELayer(s.Layer(i));
            u.mVariable.mUnknown115=s.Dead(i);
            u.mVariable.mUnknown117=s.Alternate(i);
            u.mVariable.mUnknown1C[0]=s.Health(i);
            u.mUnitVariable.mUnknown20=s.Attached(i)?1<<14:0;
            auto& b=*types[i];
            b.mEconomy.mMassValue=s.Mass(i);
            b.mEconomy.mEnergyValue=s.Energy(i);
            auto& fp=s.Alternate(i)?b.mAltFootprint:b.mFootprint;
            fp.mSizeX=1;fp.mSizeZ=s.Footprint(i)>>8;
            if (s.Armed(i)) b.mResolvedWeapons.push_back(&bp);
            auto v=s.Position(i);
            u.mVariable.mTransform28.position=cmdr::Vec(v);
            entries[i]=std::make_unique<SpatialEntry>(db,0x100,&u);
            entries[i]->Update({{v.x-.25f,v.y-.25f,v.z-.25f},{v.x+.25f,v.y+.25f,v.z+.25f}});
        }
        for (int i=0;i<N-1;++i) recon.mOrdered.push_back(&blips[s.First(i)]);
    }
    ~Native() { actor.mAttacker=nullptr; }
};
} // namespace reconTarget
