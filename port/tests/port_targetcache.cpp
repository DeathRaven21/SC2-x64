#include "../src/moho/AiAttackerImpl.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/EntityIntel.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/ReconBlip.h"
#include "../src/moho/SimArmy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/UnitBlueprint.h"
#include "../src/moho/WeaponBlueprint.h"
#include "targetcache_fixture.h"

namespace targetcache {
using namespace Moho;
struct Spec : ISpec {
    int NextBlueprintOrdinal() override { return 0; }
    LuaObject GetBlueprint(lua_State*,int) override { std::abort(); }
};
struct Army : SimArmy {
    Sim* GetSim() const override { return nullptr; }
    CAiBrain* GetBrain() const override { return nullptr; }
    CArmyStats* GetStats() override { return nullptr; }
};
struct Native {
    Spec spec;
    RWeaponBlueprint bp{"weapon",&spec};
    RUnitBlueprint body{"guard",&spec};
    Army army,other[3];
    SpatialDB db{64,64};
    STIMap map{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{map,mask,mask,&db};
    Sim sim;
    CAiReconDBImpl recon;
    CIntel intel[count];
    Unit units[count],owner{&sim};
    ReconBlip blips[num];
    CAiAttackerImpl a;
    UnitWeapon* w;
    Native() {
        owner.mConstant.mBlueprint=&body;owner.mArmy=&army;sim.mOccupancy=&space;
        owner.mVariable.mTransform28.position={32,0,32};a.mUnit=&owner;
        w=a.mWeapons.emplace_back(std::make_unique<UnitWeapon>()).get();
        w->InitializeAim(owner,bp,nullptr,0);
        army.mVariable.mSets[ALLIANCE_Ally].Add(2);
        army.mVariable.mPoint164={30,31};army.mVariable.mPoint174={1.5f,-2};
        army.mRecon=&recon;recon.mArmy=&army;
        for (U j=0;j<3;++j) other[j].mConstant.mIndex=j;
        for (U j=0;j<num;++j) {
            blips[j].mConstant.mEntity.value=BlipId(j);
            blips[j].mPerArmy.resize(1);
            recon.mBlips.emplace(Id(j/copies),&blips[j]);
        }
        for (U j=0;j<count;++j) {
            auto& e=units[j];e.mConstant.mEntity.value=Id(j);
            e.mSpatial=std::make_unique<EntitySpatialState>();
            e.mSpatial->intel=&intel[j];
            e.mSpatial->entry=std::make_unique<SpatialEntry>(db,0x100,&e);
            Check(recon.FindBlip(&e)==(j+1<count?&blips[j*copies]:nullptr));
        }
    }
    void Resize() {
        auto& v=owner.mGuardState->targets;
        for (U n:{3u,23u,2u,0u}) {
            v.resize(n,ScopedWeakPtr<Entity>(&units[0]));
            Check(v.size()==n);
            for (const auto& entry:v) Check(entry.Get()==&units[0]);
            if (n==23) {
                v[8].Set(&units[1]);v[9].Set(nullptr);
                v.EraseRange(v.begin()+3,v.begin()+8);
                Check(v.size()==18 && v[3].Get()==&units[1] && !v[4].Get());
            }
        }
        Check(!units[0].CScriptObject::mWeakHead);
    }
    void Prepare(const Sample& s) {
        sim.mTick=int(s.tick);
        owner.mAttacker=s.weapon?&a:nullptr;owner.mVariable.mUnknown114=s.building;
        body.mAI.mGuardScanRadius=s.radius;w->mAttributes.mMaxRadius=s.shoot;
        bp.mTrackingRadius=s.tracking;
        army.mVariable.mUnknown16C=s.rush;army.mVariable.mUnknown170=s.protect;
        for (U i=0;i<num;++i) blips[i].mPerArmy[0].mFlags=s.flags[i];
        for (U i=0;i<count;++i) {
            auto& e=units[i];const auto& t=s.members[i];
            e.mVariable.mUnknown115=t.dead;e.mUnknown1A1=t.destroyed;e.mArmy=&other[t.ally?2:1];
            intel[i].mFlags[0]={t.available,t.jammer};
            auto& p=e.mVariable.mTransform28.position;
            p={t.p.x,t.p.y,t.p.z};
            gpg::Vector3 ext{.5f,1,.5f};e.mSpatial->entry->Update({p-ext,p+ext});
        }
    }
    void Refresh(U interval) {
        auto& state=*owner.mGuardState;
        auto& list=state.Candidates(owner,interval);
        std::printf("%x/%u:",U(state.scanTick),U(list.capacity()));
        for (const auto& link:list) std::printf("%x,",link.Get()->mConstant.mEntity.value);
        std::putchar(' ');
    }
    ~Native() {
        owner.mGuardState.reset();
        for (auto& e:units) Check(!e.CScriptObject::mWeakHead);
        for (auto& b:blips) Check(!b.mWeakHead);
    }
};
} // namespace targetcache
int main(int argc,char** argv) { return targetcache::Cases<targetcache::Native>(argc,argv); }