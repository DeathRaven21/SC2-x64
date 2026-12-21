#include "ai_brain_lua.h"
#include "aipick_fixture.h"
#include "build_occupancy.h"
#include "../src/moho/AiReconDB.h"
#include "../src/moho/EntityDB.h"
#include "../src/moho/ReconBlip.h"

#include <windows.h>
namespace aipick {
using namespace aibrain64;

struct Data : Catalog {
    RUnitBlueprint bp[4]{{"a",this},{"b",this},{"c",this},{"d",this}};
    RBlueprint* AtOrdinal(int n) const override {
        return n>=32 && n<36 ? const_cast<RUnitBlueprint*>(bp+(n-32)):nullptr;
    }
};
struct Native : Host {
    Data data;
    Vm game{*this};
    EntityDB db;
    occupancy::Spatial movement;
    SpatialDB grid{128,128};
    BuildOccupancy space{movement.map,movement.ground,movement.water,&grid};
    CAiReconDBImpl recon;
    EntityCategory cats[4];
    Unit units[count];
    ReconBlip blips[count];
    std::unique_ptr<SpatialEntry> entries[count];
    CPlatoon group;
    CSquad* squad;
    Native() {
        game.Describe("PickBestAttackVector","PickBestAttackVector",true);
        game.Initialize(init);
        sim.mRules=&data;
        sim.mEntities=&db;
        sim.mLua=game.L;
        sim.mOccupancy=&space;
        sim.mMap=&movement.map;
        game.army.mConstant.mIndex=army[0];
        game.enemy.mConstant.mIndex=army[1];
        game.army.mVariable.mSets[2].Add(army[1]);
        game.army.mRecon=game.enemy.mRecon=&recon;
        game.army.mFirstUnitOrdinal=32;
        game.army.mLastUnitOrdinal=35;
        game.army.mUnitSets.resize(4);
        for (U j=0;j<4;++j) {
            data.bp[j].mBlueprintOrdinal=int(j+32);
            cats[j].mHelper.mRules=&data;
            cats[0].mSet.Add(j+32);
            cats[j%2 ? 3:1].mSet.Add(j+32);
        }
        for (U j=0;j<count;++j) {
            auto& u=units[j];
            u.mConstant.mEntity.value=Id(j);
            u.mConstant.mBlueprint=data.bp+j%4;
            u.mArmy=ArmyOf(j) ? &game.enemy:&game.army;
            if (!ArmyOf(j)) Check(game.army.mUnitSets[j].Insert(&u).second);
            entries[j]=std::make_unique<SpatialEntry>(grid,0x100,&u);
            recon.mOrdered.push_back(blips+(count-1-j));
        }
        UnitSet copied;
        copied=game.army.mUnitSets.front();
        Check(copied.mMembers.size()==1 && copied.mMembers[0]==&units[0]);
        group.mSim=&sim;
        group.mArmy=&game.army;
        Check(group.Attach(Global(game.L,"group")));
        squad=&group.AddSquad(SQUADCLASS_Attack,"row");
        group.AddSquad(SQUADCLASS_Artillery,"row");
        for (U j=0;j<3;++j) group.Assign(units[j],SQUADCLASS_Attack);
        PutCategory(game.L,data,"all",{32,33,34,35});
        PutCategory(game.L,data,"even",{32,34});
        PutCategory(game.L,data,"empty",{});
        PutCategory(game.L,data,"odd",{33,35});
    }
    // Native guards for a script that mutates the data being searched.
    ~Native() {
        CTaskStage stage;
        game.self.mTaskStages[5]=&stage;
        game.self.mCurrentEnemy=&game.enemy;
        game.self.mAttackVectors={{{8,1,2},{1,1,1}},{{40,1,1},{1,1,1}}};
        for (auto& unit:units) unit.mUnitVariable.mMovement=RULEUMT_Air;
        aibrain64::Run(game.vm,R"lua(
            local traces=0
            function import(name)
                if name=='/lua/ai/platoon.lua' then return {Platoon={}} end
                return {
                    clear=function()
                        traces=traces+1
                        brain:SetUpAttackVectorsToArmy(all)
                        return true
                    end,
                    disband=function() brain:DisbandPlatoon(temporary) return true end,
                    fail=function() error('synthetic callback') end
                }
            end
            function pick(unit,callback)
                return brain:PickBestAttackVector(unit,'Attack','Enemy','Closest',empty,
                                                    '/fixture/filter.lua',callback)
            end
            local ok,message=pcall(pick,group,'fail')
            assert(not ok and string.find(message,'synthetic callback'))
            assert(pick(group,'clear') and traces==2)
        )lua");
        Check(game.self.mAttackVectors.empty());
        game.self.mAttackVectors={{{8,1,2},{1,1,1}},{{40,1,1},{1,1,1}}};
        auto* temp=game.army.MakePlatoon("temporary","Idle");
        temp->Assign(units[3],SQUADCLASS_Attack);
        Check(temp->Table().Push());
        lua_setglobal(game.L,"temporary");
        aibrain64::Run(game.vm,"assert(pick(temporary,'disband')==nil)");
        Check(game.army.mPlatoons.empty() && !units[3].mPlatoon);
        game.self.mTaskStages[5]=nullptr;
    }
    void Start(const occupancy::Query& sample,U i) {
        recon.mBlips.clear();
        movement.Begin(sample);
        movement.Clear();
        movement.Fill(sample.mask,sample.area,sample.fill);
        for (U j=0;j<4;++j) {
            auto& bp=data.bp[j];
            bp.mFootprint=movement.main;
            bp.mAltFootprint=movement.alternate;
            bp.mEconomy.mMassValue=Mass(i,j);
            bp.mEconomy.mEnergyValue=Energy(i,j);
            bp.mResolvedWeapons.resize(Armed(i,j));
        }
        for (U j=0;j<count;++j) {
            auto f=Flags(i,j);
            auto& u=units[j];
            u.mUnitVariable.mMovement=RULEUMT_Air;
            u.mVariable.mUnknown115=(f&1) && (j!=0 || i%5==0);
            u.mVariable.mUnknown117=f&2;
            u.mUnitVariable.mUnknown20=f&4 ? 1ll<<51:0;
            u.mVariable.mLayer=f&8 ? LAYER_Water:LAYER_Land;
            u.mUnknown1A1=f&16;
            auto pos=Location(i,j);
            u.mVariable.mTransform28.position=pos;
            auto box=Bounds(pos);
            entries[j]->Update({box.low,box.high});
            recon.mBlips.emplace(Id(j),f&32 ? nullptr:&blips[j]);
            blips[j].mSource.Set(f&32 ? nullptr:&u);
        }
    }
    bool CanReach(U kind,V point) {
        units[0].mUnitVariable.mMovement=ERuleBPUnitMovementType(kind);
        return squad->CanReach(point);
    }
    void Place(U i) {
        units[0].mUnitVariable.mMovement=ERuleBPUnitMovementType(i%7==0 ? i%10:2);
        game.self.mCurrentEnemy=Enemy(i) ? &game.enemy:nullptr;
        game.self.mAttackVectors.clear();
        for (U j=0;j<Amount(i);++j) {
            auto v=choices[(i+j)%total];
            game.self.mAttackVectors.push_back({v.position,v.direction});
        }
    }
    U Best(U how,U side,U cat) {
        auto* u=game.self.FindAttackUnit(ECompareType(how),EAlliance(side),cats[cat],squad->Position());
        return u ? u->GetId().value:0;
    }
    Vector Pick(U how,U side,U cat) {
        auto v=game.self.PickBestAttackVector(group,SQUADCLASS_Attack,EAlliance(side),
            ECompareType(how),cats[cat]);
        return {v.position,v.velocity};
    }
    std::string Script(U i) {
        aibrain64::Run(game.vm,"sample("+std::to_string(i)+")");
        return Result(game.vm);
    }
};
} // namespace aipick

int main(int argc,char** argv) {
    SetErrorMode(0x8003);
    return aipick::Run<aipick::Native>(argc,argv);
}
