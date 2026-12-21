#include "ai_brain_lua.h"
#include "aiarea_fixture.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/BuildOccupancy.h"
#include "../src/moho/STIMap.h"
#include "../src/moho/EntitySpatial.h"
#include "../src/moho/ReconBlip.h"

namespace aiarea {
using namespace aibrain64;

struct OtherArmy : SimArmy {
    Sim* GetSim() const override { std::abort(); }
    CAiBrain* GetBrain() const override { std::abort(); }
    CArmyStats* GetStats() override { std::abort(); }
};
static gpg::Vector3 V(Point p) { return {p.x,p.y,p.z}; }
struct Native : Host {
    Vm game{*this};
    SpatialDB db{64,64};
    STIMap terrain{64,64};
    gpg::BitArray2D mask{64,64};
    BuildOccupancy space{terrain,mask,mask,&db};
    OtherArmy extras[4];
    SimArmy* army[armyCount]{&game.army,&game.enemy,extras,extras+1,extras+2,extras+3};
    RUnitBlueprint bp[4]{{"a",&rules},{"b",&rules},{"c",&rules},{"d",&rules}};
    EntityCategory all;
    Entity plain;
    Unit units[count];
    ReconBlip blips[count];
    CAiReconDBImpl recon;
    std::unique_ptr<SpatialEntry> entries[count];
    SpatialEntry plainEntry{db,0x100,&plain};
    Native() {
        game.Describe("GetUnitsAroundPoint","GetNumUnitsAroundPoint",true);
        game.Initialize(init);
        sim.mOccupancy=&space;
        game.army.mRecon=&recon;
        for (U j=0;j<armyCount;++j) army[j]->mConstant.mIndex=armyIndex[j];
        for (U k=0;k<3;++k) for (auto n:allegiance[k]) game.army.mVariable.mSets[k].Add(n);
        for (auto* a:army) std::printf("%u ",U(game.army.AllianceTo(a)));
        std::printf("%u\n",U(game.army.AllianceTo(nullptr)));
        for (U j=0;j<4;++j) {
            bp[j].mBlueprintOrdinal=int(ordinal[j]);
            all.mSet.Add(ordinal[j]);
        }
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            u.mSpatial=std::make_unique<EntitySpatialState>();
            u.mConstant.mEntity.value=Id(j);
            u.mConstant.mBlueprint=bp+(j%4);
            Check(u.CScriptObject::Attach(Global(game.L,Name(j).c_str())));
            entries[j]=std::make_unique<SpatialEntry>(db,j==5 ? 0x200:0x100,&u);
        }
        plain.mArmy=army[0];
        Point p{24,900,20};
        plain.mVariable.mTransform28.position=V(p);
        auto box=Bounds(p);
        plainEntry.Update({V(box.low),V(box.high)});
        PutCategory(game.L,rules,"all",{32,33,130,191});
        PutCategory(game.L,rules,"even",{32,130});
        PutCategory(game.L,rules,"odd",{33,191});
        PutCategory(game.L,rules,"empty",{});
    }
    void Step(U i) {
        recon.mBlips.clear();
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            U f=Flags(i,j);
            u.mArmy=army[ArmySlot(i,j)];
            u.mVariable.mUnknown115=f&1;
            u.mUnknown1A1=f&2;
            u.mUnitVariable.mUnknown20=f&4 ? 1ll<<51:0;
            u.mVariable.mUnknown64=f&8 ? .75f:1.f;
            auto p=Location(i,j);
            auto b=Bounds(p);
            u.mVariable.mTransform28.position=V(p);
            u.mSpatial->bounds={V(b.low),V(b.high)};
            u.mSpatial->collision=std::make_unique<DColPrimSphere>(gpg::Sphere{V(p),.875f},gpg::Vector3{});
            entries[j]->Update(u.mSpatial->bounds);
            auto* blip=f&16 ? nullptr:blips+j;
            if (j%7!=6) recon.mBlips.emplace(Id(j),blip);
            auto* old=u.CScriptObject::mWeakHead;
            Check(recon.FindBlip(&u)==(j%7==6 ? nullptr:blip));
            Check(old==u.CScriptObject::mWeakHead);
        }
        Check(!recon.FindBlip(nullptr));
        gpg::Vector3 point{24,0,20};
        auto set=game.self.GetArmyUnitsAroundPoint(all,point,32,armyIndex[i%armyCount]);
        for (auto* e:set.mMembers) std::printf("%08x,",e->mConstant.mEntity.value);
        for (U side=0;side<4;++side) for (U strict=0;strict<2;++strict)
            std::printf(" %u",U(game.self.CountAllianceUnits(all,point,32,strict!=0,EAlliance(side))));
        std::printf(" %u",U(game.self.CountEnemyUnitsAlongLine(all,V(LineStart(i)),V(LineEnd(i)))));
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        std::printf(" %u %s\n",i,Result(game.vm).c_str());
    }
};
} // namespace aiarea
int main(int argc,char** argv) {
    return aiarea::Run<aiarea::Native>(argc,argv);
}
